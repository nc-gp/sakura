#include "../../../client.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace
{
	typedef model_s* (*SetupPlayerModelFn)(int);

	struct ModelEntry
	{
		std::string path;
		std::string display;
	};

	SetupPlayerModelFn g_originalSetupPlayerModel = nullptr;
	bool g_initialized = false;
	bool g_scanned = false;
	std::vector<ModelEntry> g_models;
	std::vector<std::string> g_paths;
	std::string g_comboItems;

	model_s* g_cachedModel = nullptr;
	std::string g_cachedPath;
	std::string g_failedPath;
	int g_selectionRevision = 0;
	int g_lastSelection = -1;

	cvar_t* g_clMinModels = nullptr;
	float g_savedClMinModels = 0.0f;
	bool g_clMinModelsSaved = false;

	std::string ToLowerAscii(std::string value)
	{
		for (char& c : value)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return value;
	}

	std::filesystem::path GetModRoot()
	{
		std::string gameDir = "cstrike";
		if (g_Engine.pfnGetGameDirectory)
		{
			const char* dir = g_Engine.pfnGetGameDirectory();
			if (dir && *dir)
				gameDir = dir;
		}

		std::filesystem::path gamePath(gameDir);
		if (gamePath.is_absolute())
			return gamePath;

		return std::filesystem::path(Sakura::HLDir) / gamePath;
	}

	void BuildComboItems()
	{
		g_comboItems = "Default (server model)";
		g_comboItems.push_back('\0');

		for (const ModelEntry& entry : g_models)
		{
			g_comboItems += entry.display;
			g_comboItems.push_back('\0');
		}
	}

	int EffectiveSelection()
	{
		const int maxIndex = static_cast<int>(g_models.size());
		int selected = static_cast<int>(cvar.visual_local_model + 0.5f);
		if (selected < 0 || selected > maxIndex)
			selected = 0;

		if (static_cast<float>(selected) != cvar.visual_local_model)
			cvar.visual_local_model = static_cast<float>(selected);

		return selected;
	}

	void EnsureScanned()
	{
		if (!g_scanned)
			Sakura::LocalModel::Refresh();
	}

	void ScanModels()
	{
		namespace fs = std::filesystem;

		g_models.clear();
		g_paths.clear();

		const fs::path modRoot = GetModRoot();
		const fs::path playerRoot = modRoot / "models" / "player";

		std::error_code ec;
		if (!fs::is_directory(playerRoot, ec))
		{
			Sakura::Log::File("[localmodel] models/player directory not found at %s", playerRoot.string().c_str());
			BuildComboItems();
			return;
		}

		struct FoundModel
		{
			std::string path;
			std::string relative;
		};

		std::vector<FoundModel> found;
		fs::recursive_directory_iterator it(playerRoot, fs::directory_options::skip_permission_denied, ec);
		const fs::recursive_directory_iterator end;
		while (!ec && it != end)
		{
			std::error_code fileEc;
			if (it->is_regular_file(fileEc))
			{
				std::string extension = it->path().extension().string();
				if (ToLowerAscii(extension) == ".mdl")
				{
					std::error_code relEc;
					fs::path relMod = fs::relative(it->path(), modRoot, relEc);
					if (relEc || relMod.empty())
						relMod = it->path().lexically_relative(modRoot);

					std::error_code relPlayerEc;
					fs::path relPlayer = fs::relative(it->path(), playerRoot, relPlayerEc);
					if (relPlayerEc || relPlayer.empty())
						relPlayer = it->path().lexically_relative(playerRoot);

					if (!relMod.empty())
					{
						FoundModel model;
						model.path = relMod.generic_string();
						model.relative = relPlayer.generic_string();
						found.push_back(std::move(model));
					}
				}
			}

			it.increment(ec);
		}

		std::sort(found.begin(), found.end(), [](const FoundModel& a, const FoundModel& b)
		{
			return ToLowerAscii(a.path) < ToLowerAscii(b.path);
		});

		found.erase(std::unique(found.begin(), found.end(), [](const FoundModel& a, const FoundModel& b)
		{
			return ToLowerAscii(a.path) == ToLowerAscii(b.path);
		}), found.end());

		std::map<std::string, int> stemCounts;
		for (const FoundModel& model : found)
		{
			const fs::path relativePath(model.relative);
			const std::string stem = relativePath.filename().stem().string();
			stemCounts[ToLowerAscii(stem)]++;
		}

		for (const FoundModel& model : found)
		{
			const fs::path relativePath(model.relative);
			const std::string stem = relativePath.filename().stem().string();
			std::string display = stem;
			if (display.empty() || stemCounts[ToLowerAscii(stem)] > 1)
			{
				display = model.relative;
				if (display.size() > 4 && ToLowerAscii(display.substr(display.size() - 4)) == ".mdl")
					display.resize(display.size() - 4);
			}

			ModelEntry entry;
			entry.path = model.path;
			entry.display = display;
			g_models.push_back(std::move(entry));
			g_paths.push_back(model.path);
		}

		BuildComboItems();

		EffectiveSelection();

		Sakura::Log::File("[localmodel] found %d model(s) under %s", static_cast<int>(g_models.size()), playerRoot.string().c_str());
		for (const ModelEntry& entry : g_models)
			Sakura::Log::File("[localmodel]   %s", entry.path.c_str());
	}

	void OnSelectionChanged()
	{
		const int selection = EffectiveSelection();
		if (selection != g_lastSelection)
		{
			g_lastSelection = selection;
			++g_selectionRevision;
		}
	}

	model_s* HookedSetupPlayerModel(const int index)
	{
		if (pmove && index == pmove->player_index)
		{
			if (model_s* selected = Sakura::LocalModel::GetSelectedModel())
				return selected;
		}

		return g_originalSetupPlayerModel ? g_originalSetupPlayerModel(index) : nullptr;
	}
}

void Sakura::LocalModel::Refresh()
{
	g_scanned = true;
	g_cachedModel = nullptr;
	g_cachedPath.clear();
	g_failedPath.clear();
	g_lastSelection = -1;
	ScanModels();
	OnSelectionChanged();
	++g_selectionRevision;
}

void Sakura::LocalModel::Initialize()
{
	if (g_initialized)
		return;

	g_initialized = true;
	Refresh();

	if (g_pStudio && g_pStudio->SetupPlayerModel)
	{
		g_originalSetupPlayerModel = g_pStudio->SetupPlayerModel;
		g_pStudio->SetupPlayerModel = HookedSetupPlayerModel;
		Sakura::Log::File("[localmodel] SetupPlayerModel hooked");
	}
	else
	{
		Sakura::Log::File("[localmodel] SetupPlayerModel unavailable; local model replacement disabled");
	}

	if (EffectiveSelection() > 0)
		GetSelectedModel();
}

void Sakura::LocalModel::ResetCache()
{
	g_cachedModel = nullptr;
	g_cachedPath.clear();
	g_failedPath.clear();
	++g_selectionRevision;
}

const char* Sakura::LocalModel::ComboItems()
{
	EnsureScanned();
	return g_comboItems.c_str();
}

int Sakura::LocalModel::SelectionRevision()
{
	EnsureScanned();
	OnSelectionChanged();
	return g_selectionRevision;
}

model_s* Sakura::LocalModel::GetSelectedModel()
{
	EnsureScanned();

	const int selection = EffectiveSelection();
	if (selection <= 0)
	{
		g_cachedModel = nullptr;
		g_cachedPath.clear();
		g_failedPath.clear();
		return nullptr;
	}

	const std::string& path = g_models[static_cast<size_t>(selection - 1)].path;
	if (g_cachedModel && g_cachedPath == path)
		return g_cachedModel;

	if (g_cachedPath != path)
	{
		g_cachedModel = nullptr;
		g_cachedPath.clear();
		g_failedPath.clear();
	}

	if (g_failedPath == path)
		return nullptr;

	if (!g_Studio.Mod_ForName)
		return nullptr;

	model_s* model = g_Studio.Mod_ForName(path.c_str(), false);
	if (!model)
	{
		g_failedPath = path;
		Sakura::Log::File("[localmodel] failed to load %s", path.c_str());
		return nullptr;
	}

	void* extraData = g_Studio.Mod_Extradata ? g_Studio.Mod_Extradata(model) : nullptr;
	if (!extraData)
	{
		g_failedPath = path;
		Sakura::Log::File("[localmodel] %s has no studio data", path.c_str());
		return nullptr;
	}

	g_cachedModel = model;
	g_cachedPath = path;
	g_failedPath.clear();
	Sakura::Log::File("[localmodel] loaded %s", path.c_str());
	return model;
}

void Sakura::LocalModel::PrepareStudioDraw(entity_state_s* pplayer)
{
	if (!pplayer || !pmove)
		return;

	if (pplayer->number != pmove->player_index + 1)
		return;

	if (!GetSelectedModel())
		return;

	if (!g_clMinModels && g_Engine.pfnGetCvarPointer)
		g_clMinModels = g_Engine.pfnGetCvarPointer("cl_minmodels");

	if (g_clMinModels && g_clMinModels->value != 0.0f && !g_clMinModelsSaved)
	{
		g_savedClMinModels = g_clMinModels->value;
		g_clMinModels->value = 0.0f;
		g_clMinModelsSaved = true;
	}
}

void Sakura::LocalModel::FinishStudioDraw()
{
	if (g_clMinModelsSaved && g_clMinModels)
		g_clMinModels->value = g_savedClMinModels;

	g_clMinModelsSaved = false;
}

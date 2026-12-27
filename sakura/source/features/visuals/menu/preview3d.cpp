#include "../../../client.h"
#include "preview3d.h"

#include <cmath>
#include <cstring>

namespace
{
	typedef cl_entity_s* (*GetCurrentEntityFn)();
	typedef void (*GetViewInfoFn)(float*, float*, float*, float*);

	constexpr GLenum kGlFramebuffer = 0x8D40;
	constexpr GLenum kGlRenderbuffer = 0x8D41;
	constexpr GLenum kGlColorAttachment0 = 0x8CE0;
	constexpr GLenum kGlDepthAttachment = 0x8D00;
	constexpr GLenum kGlFramebufferComplete = 0x8CD5;
	constexpr GLenum kGlDepthComponent24 = 0x81A6;
	constexpr GLenum kGlClampToEdge = 0x812F;
	constexpr GLenum kGlCurrentProgram = 0x8B8D;
	constexpr GLenum kGlVertexArrayBinding = 0x85B5;

	typedef void (APIENTRY* PFN_GenFramebuffers)(GLsizei, GLuint*);
	typedef void (APIENTRY* PFN_BindFramebuffer)(GLenum, GLuint);
	typedef void (APIENTRY* PFN_DeleteFramebuffers)(GLsizei, const GLuint*);
	typedef void (APIENTRY* PFN_FramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
	typedef GLenum (APIENTRY* PFN_CheckFramebufferStatus)(GLenum);
	typedef void (APIENTRY* PFN_GenRenderbuffers)(GLsizei, GLuint*);
	typedef void (APIENTRY* PFN_BindRenderbuffer)(GLenum, GLuint);
	typedef void (APIENTRY* PFN_DeleteRenderbuffers)(GLsizei, const GLuint*);
	typedef void (APIENTRY* PFN_RenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei);
	typedef void (APIENTRY* PFN_FramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint);
	typedef void (APIENTRY* PFN_UseProgram)(GLuint);
	typedef void (APIENTRY* PFN_BindVertexArray)(GLuint);

	PFN_GenFramebuffers p_glGenFramebuffers = nullptr;
	PFN_BindFramebuffer p_glBindFramebuffer = nullptr;
	PFN_DeleteFramebuffers p_glDeleteFramebuffers = nullptr;
	PFN_FramebufferTexture2D p_glFramebufferTexture2D = nullptr;
	PFN_CheckFramebufferStatus p_glCheckFramebufferStatus = nullptr;
	PFN_GenRenderbuffers p_glGenRenderbuffers = nullptr;
	PFN_BindRenderbuffer p_glBindRenderbuffer = nullptr;
	PFN_DeleteRenderbuffers p_glDeleteRenderbuffers = nullptr;
	PFN_RenderbufferStorage p_glRenderbufferStorage = nullptr;
	PFN_FramebufferRenderbuffer p_glFramebufferRenderbuffer = nullptr;
	PFN_UseProgram p_glUseProgram = nullptr;
	PFN_BindVertexArray p_glBindVertexArray = nullptr;

	GLuint g_fbo = 0;
	GLuint g_colorTexture = 0;
	GLuint g_depthRenderbuffer = 0;
	bool g_fboReady = false;
	bool g_fboFailed = false;
	bool g_hasPreview = false;
	bool g_renderingPreview = false;
	bool g_loggedModelReady = false;
	bool g_loggedDrawFailure = false;
	DWORD g_modelRetryTick = 0;
	int g_previewSelectionRevision = -1;

	model_t* g_previewModel = nullptr;
	int g_previewSequence = 1;
	cl_entity_s g_previewEntity = {};

	Vector g_cameraOrigin;
	Vector g_cameraRight;
	Vector g_cameraUp;
	Vector g_cameraForward;
	float g_projectionMatrix[16] = {};
	float g_viewMatrix[16] = {};
	Sakura::Preview3D::PreviewTarget g_target = Sakura::Preview3D::PreviewTarget::Enemy;
	constexpr float kDefaultPlayerYaw = 0.45f;
	constexpr float kDefaultPlayerPitch = 0.08f;
	constexpr float kDefaultWorldYaw = 1.05f;
	constexpr float kDefaultWorldPitch = 0.12f;
	float g_cameraYaw = kDefaultPlayerYaw;
	float g_cameraPitch = kDefaultPlayerPitch;
	float g_cameraDistance = 140.0f;
	Vector g_focusCenter(3.84f, -6.57f, -3.43f);
	bool g_focusInitialized = false;
	Sakura::Preview3D::PreviewOverlay g_overlay;

	bool IsWorldTarget()
	{
		return g_target == Sakura::Preview3D::PreviewTarget::World;
	}

	void ResetForTarget(const Sakura::Preview3D::PreviewTarget target)
	{
		if (g_target == target)
			return;

		g_target = target;
		g_previewModel = nullptr;
		g_modelRetryTick = 0;
		g_previewSelectionRevision = -1;
		g_loggedModelReady = false;
		g_loggedDrawFailure = false;
		g_focusInitialized = false;
		g_cameraDistance = 140.0f;
		g_focusCenter = target == Sakura::Preview3D::PreviewTarget::World ? Vector(0.0f, 0.0f, 0.0f) : Vector(3.84f, -6.57f, -3.43f);
		if (target == Sakura::Preview3D::PreviewTarget::World)
		{
			g_cameraYaw = kDefaultWorldYaw;
			g_cameraPitch = kDefaultWorldPitch;
		}
		else
		{
			g_cameraYaw = kDefaultPlayerYaw;
			g_cameraPitch = kDefaultPlayerPitch;
		}
		g_overlay.valid = false;
		g_overlay.skeleton.clear();
		g_overlay.hitboxes.clear();
	}

	void* LoadGLProc(const char* name, const char* extName)
	{
		PROC proc = wglGetProcAddress(name);
		if (!proc && extName)
			proc = wglGetProcAddress(extName);
		if (!proc)
		{
			HMODULE opengl = GetModuleHandleA("opengl32.dll");
			if (opengl)
			{
				proc = GetProcAddress(opengl, name);
				if (!proc && extName)
					proc = GetProcAddress(opengl, extName);
			}
		}
		return reinterpret_cast<void*>(proc);
	}

	bool LoadGLFunctions()
	{
		if (p_glGenFramebuffers)
			return true;

		p_glGenFramebuffers = reinterpret_cast<PFN_GenFramebuffers>(LoadGLProc("glGenFramebuffers", "glGenFramebuffersEXT"));
		p_glBindFramebuffer = reinterpret_cast<PFN_BindFramebuffer>(LoadGLProc("glBindFramebuffer", "glBindFramebufferEXT"));
		p_glDeleteFramebuffers = reinterpret_cast<PFN_DeleteFramebuffers>(LoadGLProc("glDeleteFramebuffers", "glDeleteFramebuffersEXT"));
		p_glFramebufferTexture2D = reinterpret_cast<PFN_FramebufferTexture2D>(LoadGLProc("glFramebufferTexture2D", "glFramebufferTexture2DEXT"));
		p_glCheckFramebufferStatus = reinterpret_cast<PFN_CheckFramebufferStatus>(LoadGLProc("glCheckFramebufferStatus", "glCheckFramebufferStatusEXT"));
		p_glGenRenderbuffers = reinterpret_cast<PFN_GenRenderbuffers>(LoadGLProc("glGenRenderbuffers", "glGenRenderbuffersEXT"));
		p_glBindRenderbuffer = reinterpret_cast<PFN_BindRenderbuffer>(LoadGLProc("glBindRenderbuffer", "glBindRenderbufferEXT"));
		p_glDeleteRenderbuffers = reinterpret_cast<PFN_DeleteRenderbuffers>(LoadGLProc("glDeleteRenderbuffers", "glDeleteRenderbuffersEXT"));
		p_glRenderbufferStorage = reinterpret_cast<PFN_RenderbufferStorage>(LoadGLProc("glRenderbufferStorage", "glRenderbufferStorageEXT"));
		p_glFramebufferRenderbuffer = reinterpret_cast<PFN_FramebufferRenderbuffer>(LoadGLProc("glFramebufferRenderbuffer", "glFramebufferRenderbufferEXT"));
		p_glUseProgram = reinterpret_cast<PFN_UseProgram>(LoadGLProc("glUseProgram", nullptr));
		p_glBindVertexArray = reinterpret_cast<PFN_BindVertexArray>(LoadGLProc("glBindVertexArray", nullptr));

		return p_glGenFramebuffers && p_glBindFramebuffer && p_glDeleteFramebuffers
			&& p_glFramebufferTexture2D && p_glCheckFramebufferStatus
			&& p_glGenRenderbuffers && p_glBindRenderbuffer && p_glDeleteRenderbuffers
			&& p_glRenderbufferStorage && p_glFramebufferRenderbuffer;
	}

	void ReleaseFramebuffer()
	{
		if (!p_glDeleteFramebuffers || !p_glDeleteRenderbuffers)
		{
			g_fbo = 0;
			g_colorTexture = 0;
			g_depthRenderbuffer = 0;
			g_fboReady = false;
			g_hasPreview = false;
			return;
		}

		if (g_fbo)
		{
			p_glBindFramebuffer(kGlFramebuffer, 0);
			p_glDeleteFramebuffers(1, &g_fbo);
			g_fbo = 0;
		}

		if (g_depthRenderbuffer)
		{
			p_glBindRenderbuffer(kGlRenderbuffer, 0);
			p_glDeleteRenderbuffers(1, &g_depthRenderbuffer);
			g_depthRenderbuffer = 0;
		}

		if (g_colorTexture)
		{
			glDeleteTextures(1, &g_colorTexture);
			g_colorTexture = 0;
		}

		g_fboReady = false;
		g_hasPreview = false;
	}

	bool EnsureFramebuffer()
	{
		if (g_fboReady)
			return true;
		if (g_fboFailed)
			return false;

		if (!LoadGLFunctions())
		{
			g_fboFailed = true;
			Sakura::Log::File("[preview3d] framebuffer functions unavailable; using 2D preview");
			return false;
		}

		GLint previousTexture = 0;
		GLint previousFramebuffer = 0;
		GLint previousRenderbuffer = 0;
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
		glGetIntegerv(0x8CA6, &previousFramebuffer); // GL_FRAMEBUFFER_BINDING
		glGetIntegerv(0x8CA7, &previousRenderbuffer); // GL_RENDERBUFFER_BINDING

		glGenTextures(1, &g_colorTexture);
		glBindTexture(GL_TEXTURE_2D, g_colorTexture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kGlClampToEdge);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kGlClampToEdge);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, Sakura::Preview3D::kTextureWidth, Sakura::Preview3D::kTextureHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

		p_glGenFramebuffers(1, &g_fbo);
		p_glBindFramebuffer(kGlFramebuffer, g_fbo);
		p_glFramebufferTexture2D(kGlFramebuffer, kGlColorAttachment0, GL_TEXTURE_2D, g_colorTexture, 0);

		p_glGenRenderbuffers(1, &g_depthRenderbuffer);
		p_glBindRenderbuffer(kGlRenderbuffer, g_depthRenderbuffer);
		p_glRenderbufferStorage(kGlRenderbuffer, kGlDepthComponent24, Sakura::Preview3D::kTextureWidth, Sakura::Preview3D::kTextureHeight);
		p_glFramebufferRenderbuffer(kGlFramebuffer, kGlDepthAttachment, kGlRenderbuffer, g_depthRenderbuffer);

		const GLenum status = p_glCheckFramebufferStatus(kGlFramebuffer);
		p_glBindFramebuffer(kGlFramebuffer, static_cast<GLuint>(previousFramebuffer));
		p_glBindRenderbuffer(kGlRenderbuffer, static_cast<GLuint>(previousRenderbuffer));
		glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));

		if (status != kGlFramebufferComplete)
		{
			Sakura::Log::File("[preview3d] framebuffer incomplete (0x%X); using 2D preview", (unsigned int)status);
			ReleaseFramebuffer();
			g_fboFailed = true;
			return false;
		}

		g_fboReady = true;
		Sakura::Log::File("[preview3d] framebuffer ready (%dx%d)", Sakura::Preview3D::kTextureWidth, Sakura::Preview3D::kTextureHeight);
		return true;
	}

	model_t* LoadPreviewModel()
	{
		if (g_previewModel)
			return g_previewModel;

		const DWORD now = GetTickCount();
		if (g_modelRetryTick && now - g_modelRetryTick < 1000)
			return nullptr;

		if (!g_Studio.Mod_ForName)
			return nullptr;

		if (g_target == Sakura::Preview3D::PreviewTarget::Local)
		{
			if (model_s* selectedModel = Sakura::LocalModel::GetSelectedModel())
			{
				g_previewModel = selectedModel;
				Sakura::Log::File("[preview3d] loaded selected local model %s", selectedModel->name ? selectedModel->name : "(unnamed)");
				return selectedModel;
			}

			if (Sakura::Player::Local::InGame() && pmove && g_Studio.SetupPlayerModel && pmove->player_index >= 0 && pmove->player_index < 32)
			{
				model_t* localModel = g_Studio.SetupPlayerModel(pmove->player_index);
				if (localModel && localModel->name)
				{
					g_previewModel = localModel;
					Sakura::Log::File("[preview3d] loaded local model %s", localModel->name);
					return localModel;
				}
			}
		}

		static const char* const enemyCandidates[] = {
			"models/player/leet/leet.mdl",
			"models/player/gign/gign.mdl",
			"models/player.mdl",
		};
		static const char* const localTtCandidates[] = {
			"models/player/leet/leet.mdl",
			"models/player/gign/gign.mdl",
			"models/player.mdl",
		};
		static const char* const localCtCandidates[] = {
			"models/player/gign/gign.mdl",
			"models/player/leet/leet.mdl",
			"models/player.mdl",
		};
		static const char* const worldCandidates[] = {
			"models/w_ak47.mdl",
			"models/w_deagle.mdl",
			"models/w_awp.mdl",
		};

		const char* const* candidates = enemyCandidates;
		int count = static_cast<int>(sizeof(enemyCandidates) / sizeof(enemyCandidates[0]));
		if (g_target == Sakura::Preview3D::PreviewTarget::Local)
		{
			const bool tt = g_Local.iTeam == TEAM_TT;
			candidates = tt ? localTtCandidates : localCtCandidates;
			count = static_cast<int>(sizeof(localTtCandidates) / sizeof(localTtCandidates[0]));
		}
		else if (g_target == Sakura::Preview3D::PreviewTarget::World)
		{
			candidates = worldCandidates;
			count = static_cast<int>(sizeof(worldCandidates) / sizeof(worldCandidates[0]));
		}

		for (int i = 0; i < count; ++i)
		{
			model_t* model = g_Studio.Mod_ForName(candidates[i], false);
			if (model)
			{
				g_previewModel = model;
				Sakura::Log::File("[preview3d] loaded model %s", candidates[i]);
				return model;
			}
		}

		g_modelRetryTick = now;
		return nullptr;
	}

	int FindIdleSequence(studiohdr_t* header)
	{
		if (!header || header->numseq <= 0 || header->seqindex <= 0)
			return 0;

		const mstudioseqdesc_t* sequences = reinterpret_cast<const mstudioseqdesc_t*>((const byte*)header + header->seqindex);
		for (int i = 0; i < header->numseq; ++i)
		{
			if (strstr(sequences[i].label, "idle"))
				return i;
		}
		return header->numseq > 1 ? 1 : 0;
	}

	cl_entity_s* PreviewGetCurrentEntity()
	{
		return &g_previewEntity;
	}

	void PreviewGetViewInfo(float* origin, float* up, float* right, float* forward)
	{
		if (origin)
		{
			origin[0] = g_cameraOrigin.x;
			origin[1] = g_cameraOrigin.y;
			origin[2] = g_cameraOrigin.z;
		}
		if (up)
		{
			up[0] = g_cameraUp.x;
			up[1] = g_cameraUp.y;
			up[2] = g_cameraUp.z;
		}
		if (right)
		{
			right[0] = g_cameraRight.x;
			right[1] = g_cameraRight.y;
			right[2] = g_cameraRight.z;
		}
		if (forward)
		{
			forward[0] = g_cameraForward.x;
			forward[1] = g_cameraForward.y;
			forward[2] = g_cameraForward.z;
		}
	}

	void BuildPerspectiveMatrix(const float fovYDegrees, const float aspect, const float nearPlane, const float farPlane, float out[16])
	{
		memset(out, 0, sizeof(float) * 16);
		const float f = 1.0f / tanf(fovYDegrees * 0.5f * static_cast<float>(M_PI / 180.0));
		out[0] = f / aspect;
		out[5] = f;
		out[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
		out[11] = -1.0f;
		out[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
	}

	void BuildViewMatrix(const Vector& eye, const Vector& target, const Vector& up, float out[16])
	{
		const Vector forward = (target - eye).Normalized();
		Vector right(0.0f, 0.0f, 0.0f);
		right.CrossProduct(forward, up);
		right.Normalize();
		Vector cameraUp(0.0f, 0.0f, 0.0f);
		cameraUp.CrossProduct(right, forward);
		cameraUp.Normalize();

		out[0] = right.x;
		out[1] = cameraUp.x;
		out[2] = -forward.x;
		out[3] = 0.0f;
		out[4] = right.y;
		out[5] = cameraUp.y;
		out[6] = -forward.y;
		out[7] = 0.0f;
		out[8] = right.z;
		out[9] = cameraUp.z;
		out[10] = -forward.z;
		out[11] = 0.0f;
		out[12] = -DotProduct(right, eye);
		out[13] = -DotProduct(cameraUp, eye);
		out[14] = DotProduct(forward, eye);
		out[15] = 1.0f;

		g_cameraOrigin = eye;
		g_cameraRight = right;
		g_cameraUp = cameraUp;
		g_cameraForward = forward;
	}

	cl_entity_s** GetEngineCurrentEntitySlot()
	{
		if (!c_Offset.HwBase || c_Offset.HwSize <= 0xEC98FC + sizeof(void*))
			return nullptr;

		cl_entity_s** slot = reinterpret_cast<cl_entity_s**>(static_cast<uintptr_t>(c_Offset.HwBase) + 0xEC98FC);
		const DWORD current = reinterpret_cast<DWORD>(*slot);
		if (current && (current < c_Offset.HwBase || current >= c_Offset.HwBase + c_Offset.HwSize))
			return nullptr;
		return slot;
	}

	float ComputeFitDistance(const Vector& minBounds, const Vector& maxBounds, const float yaw, const float pitch)
	{
		const float aspect = static_cast<float>(Sakura::Preview3D::kTextureWidth) / static_cast<float>(Sakura::Preview3D::kTextureHeight);
		constexpr float kFovY = 34.0f;
		const float f = 1.0f / tanf(kFovY * 0.5f * static_cast<float>(M_PI / 180.0));
		const float projX = f / aspect;
		const float projY = f;

		const float cp = cosf(pitch);
		const Vector forward(-cosf(yaw) * cp, -sinf(yaw) * cp, -sinf(pitch));
		const Vector worldUp(0.0f, 0.0f, 1.0f);
		Vector right(0.0f, 0.0f, 0.0f);
		right.CrossProduct(forward, worldUp);
		right.Normalize();
		Vector up(0.0f, 0.0f, 0.0f);
		up.CrossProduct(right, forward);
		up.Normalize();

		const Vector center = (minBounds + maxBounds) * 0.5f;
		const float limitX = IsWorldTarget() ? 0.84f : 0.80f;
		const float limitY = IsWorldTarget() ? 0.78f : 0.74f;
		float distance = 40.0f;

		for (int ix = 0; ix < 2; ++ix)
		{
			for (int iy = 0; iy < 2; ++iy)
			{
				for (int iz = 0; iz < 2; ++iz)
				{
					const Vector corner(
						ix ? maxBounds.x : minBounds.x,
						iy ? maxBounds.y : minBounds.y,
						iz ? maxBounds.z : minBounds.z);
					const Vector rel = corner - center;
					const float camX = fabsf(DotProduct(right, rel));
					const float camY = fabsf(DotProduct(up, rel));
					const float camZ = DotProduct(forward, rel);
					const float reqX = projX * camX / limitX - camZ;
					const float reqY = projY * camY / limitY - camZ;
					if (reqX > distance)
						distance = reqX;
					if (reqY > distance)
						distance = reqY;
				}
			}
		}

		if (distance < 30.0f)
			distance = 30.0f;
		else if (distance > 600.0f)
			distance = 600.0f;
		return distance;
	}

	bool ProjectPreviewPoint(const Vector& world, float& outX, float& outY)
	{
		const Vector delta = world - g_cameraOrigin;
		const float viewZ = DotProduct(g_cameraForward, delta);
		if (viewZ <= 0.1f)
			return false;

		const float viewX = DotProduct(g_cameraRight, delta);
		const float viewY = DotProduct(g_cameraUp, delta);
		const float ndcX = (g_projectionMatrix[0] * viewX) / viewZ;
		const float ndcY = (g_projectionMatrix[5] * viewY) / viewZ;
		outX = (ndcX * 0.5f + 0.5f) * Sakura::Preview3D::kTextureWidth;
		const float glY = (ndcY * 0.5f + 0.5f) * Sakura::Preview3D::kTextureHeight;
		outY = Sakura::Preview3D::kTextureHeight - glY;
		return true;
	}

	void TransformPreviewPoint(const Vector& in, const float matrix[3][4], Vector& out)
	{
		out.x = in.x * matrix[0][0] + in.y * matrix[0][1] + in.z * matrix[0][2] + matrix[0][3];
		out.y = in.x * matrix[1][0] + in.y * matrix[1][1] + in.z * matrix[1][2] + matrix[1][3];
		out.z = in.x * matrix[2][0] + in.y * matrix[2][1] + in.z * matrix[2][2] + matrix[2][3];
	}

	void BuildPreviewOverlay(studiohdr_t* header)
	{
		g_overlay.valid = false;
		g_overlay.skeleton.clear();
		g_overlay.hitboxes.clear();
		g_overlay.modelName = (g_previewModel && g_previewModel->name) ? Sakura::Strings::getfilename(g_previewModel->name) : std::string();

		if (!header || !g_Studio.StudioGetBoneTransform)
			return;

		BoneMatrix_t* boneMatrices = reinterpret_cast<BoneMatrix_t*>(g_Studio.StudioGetBoneTransform());
		if (!boneMatrices)
			return;

		mstudiobone_t* bones = (header->numbones > 0 && header->boneindex > 0)
			? reinterpret_cast<mstudiobone_t*>((byte*)header + header->boneindex)
			: nullptr;

		Vector worldMin(1e9f, 1e9f, 1e9f);
		Vector worldMax(-1e9f, -1e9f, -1e9f);
		bool haveWorldBounds = false;
		auto includeWorldPoint = [&](const Vector& p)
		{
			if (p.x < worldMin.x) worldMin.x = p.x;
			if (p.y < worldMin.y) worldMin.y = p.y;
			if (p.z < worldMin.z) worldMin.z = p.z;
			if (p.x > worldMax.x) worldMax.x = p.x;
			if (p.y > worldMax.y) worldMax.y = p.y;
			if (p.z > worldMax.z) worldMax.z = p.z;
			haveWorldBounds = true;
		};

		float ox = 0.0f, oy = 0.0f;
		Vector origin(0.0f, 0.0f, 0.0f);
		if (bones && header->numbones > 0)
			origin = Vector((*boneMatrices)[0][0][3], (*boneMatrices)[0][1][3], (*boneMatrices)[0][2][3]);
		includeWorldPoint(origin);
		const bool originVisible = ProjectPreviewPoint(origin, ox, oy);
		if (originVisible)
		{
			g_overlay.originX = ox;
			g_overlay.originY = oy;
		}

		if (bones)
		{
			for (int i = 0; i < header->numbones && i < MAXSTUDIOBONES; ++i)
			{
				const Vector vBone((*boneMatrices)[i][0][3], (*boneMatrices)[i][1][3], (*boneMatrices)[i][2][3]);
				includeWorldPoint(vBone);

				const int parent = bones[i].parent;
				if (parent < 0 || parent >= MAXSTUDIOBONES)
					continue;

				const Vector vParent((*boneMatrices)[parent][0][3], (*boneMatrices)[parent][1][3], (*boneMatrices)[parent][2][3]);
				float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
				if (ProjectPreviewPoint(vBone, x0, y0) && ProjectPreviewPoint(vParent, x1, y1))
					g_overlay.skeleton.push_back({ x0, y0, x1, y1 });
			}
		}

		// Compute the visible mesh bounds in world and screen space. These are used
		// for automatic camera framing and as a fallback box for models without hitboxes.
		float vertexMinX = 1e9f, vertexMinY = 1e9f, vertexMaxX = -1e9f, vertexMaxY = -1e9f;
		bool haveVertexBounds = false;
		auto includeVertexPoint = [&](const float x, const float y)
		{
			if (x < vertexMinX) vertexMinX = x;
			if (x > vertexMaxX) vertexMaxX = x;
			if (y < vertexMinY) vertexMinY = y;
			if (y > vertexMaxY) vertexMaxY = y;
			haveVertexBounds = true;
		};

		mstudiobodyparts_t* bodyParts = (header->numbodyparts > 0 && header->bodypartindex > 0)
			? reinterpret_cast<mstudiobodyparts_t*>((byte*)header + header->bodypartindex)
			: nullptr;
		if (bodyParts)
		{
			for (int i = 0; i < header->numbodyparts; ++i)
			{
				if (bodyParts[i].nummodels <= 0 || bodyParts[i].modelindex <= 0)
					continue;

				mstudiomodel_t* models = reinterpret_cast<mstudiomodel_t*>((byte*)header + bodyParts[i].modelindex);
				for (int m = 0; m < bodyParts[i].nummodels; ++m)
				{
					const mstudiomodel_t& subModel = models[m];
					if (subModel.numverts <= 0 || subModel.vertindex <= 0 || subModel.vertinfoindex <= 0)
						continue;

					const Vector* verts = reinterpret_cast<const Vector*>((const byte*)header + subModel.vertindex);
					const byte* vertBones = reinterpret_cast<const byte*>(header) + subModel.vertinfoindex;
					for (int v = 0; v < subModel.numverts; ++v)
					{
						const int bone = vertBones[v];
						if (bone < 0 || bone >= MAXSTUDIOBONES)
							continue;

						Vector world;
						TransformPreviewPoint(verts[v], (*boneMatrices)[bone], world);
						includeWorldPoint(world);
						float px = 0.0f, py = 0.0f;
						if (ProjectPreviewPoint(world, px, py))
							includeVertexPoint(px, py);
					}
				}
			}
		}

		float hitMinX = 1e9f, hitMinY = 1e9f, hitMaxX = -1e9f, hitMaxY = -1e9f;
		bool haveHitboxBounds = false;
		if (originVisible)
		{
			hitMinX = hitMaxX = ox;
			hitMinY = hitMaxY = oy;
		}
		auto includeHitPoint = [&](const float x, const float y)
		{
			if (x < hitMinX) hitMinX = x;
			if (x > hitMaxX) hitMaxX = x;
			if (y < hitMinY) hitMinY = y;
			if (y > hitMaxY) hitMaxY = y;
		};

		mstudiobbox_t* hitboxList = (header->numhitboxes > 0 && header->hitboxindex > 0)
			? reinterpret_cast<mstudiobbox_t*>((byte*)header + header->hitboxindex)
			: nullptr;

		static constexpr int kBoxEdges[12][2] = {
			{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 2, 4 }, { 4, 5 }, { 5, 6 },
			{ 6, 7 }, { 1, 5 }, { 0, 6 }, { 3, 7 }, { 7, 4 }, { 0, 3 },
		};

		if (hitboxList)
		{
			for (int i = 0; i < header->numhitboxes; ++i)
			{
				const int bone = hitboxList[i].bone;
				if (bone < 0 || bone >= MAXSTUDIOBONES)
					continue;

				const Vector vCubePoints[8] = {
					Vector(hitboxList[i].bbmin.x, hitboxList[i].bbmin.y, hitboxList[i].bbmin.z),
					Vector(hitboxList[i].bbmin.x, hitboxList[i].bbmax.y, hitboxList[i].bbmin.z),
					Vector(hitboxList[i].bbmax.x, hitboxList[i].bbmax.y, hitboxList[i].bbmin.z),
					Vector(hitboxList[i].bbmax.x, hitboxList[i].bbmin.y, hitboxList[i].bbmin.z),
					Vector(hitboxList[i].bbmax.x, hitboxList[i].bbmax.y, hitboxList[i].bbmax.z),
					Vector(hitboxList[i].bbmin.x, hitboxList[i].bbmax.y, hitboxList[i].bbmax.z),
					Vector(hitboxList[i].bbmin.x, hitboxList[i].bbmin.y, hitboxList[i].bbmax.z),
					Vector(hitboxList[i].bbmax.x, hitboxList[i].bbmin.y, hitboxList[i].bbmax.z),
				};

				Vector vCubePointsTrans[8];
				for (int x = 0; x < 8; ++x)
					TransformPreviewPoint(vCubePoints[x], (*boneMatrices)[bone], vCubePointsTrans[x]);

				if (Sakura::Hitboxes::IsShield(vCubePointsTrans))
					continue;

				float px[8] = {}, py[8] = {};
				bool visible[8] = {};
				for (int x = 0; x < 8; ++x)
				{
					visible[x] = ProjectPreviewPoint(vCubePointsTrans[x], px[x], py[x]);
					if (visible[x])
					{
						includeHitPoint(px[x], py[x]);
						haveHitboxBounds = true;
					}
				}

				for (const auto& edge : kBoxEdges)
				{
					if (visible[edge[0]] && visible[edge[1]])
						g_overlay.hitboxes.push_back({ px[edge[0]], py[edge[0]], px[edge[1]], py[edge[1]] });
				}
			}
		}

		if (haveWorldBounds && !g_focusInitialized)
		{
			g_focusCenter = (worldMin + worldMax) * 0.5f;
			g_cameraDistance = ComputeFitDistance(worldMin, worldMax, g_cameraYaw, g_cameraPitch);
			g_focusInitialized = true;
		}

		if (haveHitboxBounds || haveVertexBounds)
		{
			const float minX = haveHitboxBounds ? hitMinX : vertexMinX;
			const float minY = haveHitboxBounds ? hitMinY : vertexMinY;
			const float maxX = haveHitboxBounds ? hitMaxX : vertexMaxX;
			const float maxY = haveHitboxBounds ? hitMaxY : vertexMaxY;
			g_overlay.boxX = floorf(minX);
			g_overlay.boxY = floorf(minY);
			g_overlay.boxW = floorf(maxX) - g_overlay.boxX + 1.0f;
			g_overlay.boxH = floorf(maxY) - g_overlay.boxY + 1.0f;
			g_overlay.valid = g_overlay.boxW > 0.0f && g_overlay.boxH > 0.0f;
		}
	}

	bool RenderPreviewModel()
	{
		if (g_target == Sakura::Preview3D::PreviewTarget::Local)
		{
			const int selectionRevision = Sakura::LocalModel::SelectionRevision();
			if (selectionRevision != g_previewSelectionRevision)
			{
				g_previewSelectionRevision = selectionRevision;
				g_previewModel = nullptr;
				g_modelRetryTick = 0;
				g_loggedModelReady = false;
				g_loggedDrawFailure = false;
				g_focusInitialized = false;
				g_cameraDistance = 140.0f;
			}
		}

		model_t* model = LoadPreviewModel();
		if (!model)
			return false;

		studiohdr_t* header = static_cast<studiohdr_t*>(g_Studio.Mod_Extradata(model));
		if (!header)
			return false;

		g_previewSequence = FindIdleSequence(header);

		const float clientTime = g_Engine.GetClientTime ? g_Engine.GetClientTime() : 0.0f;

		memset(&g_previewEntity, 0, sizeof(g_previewEntity));
		g_previewEntity.index = 1;
		g_previewEntity.player = 0;
		g_previewEntity.model = model;
		g_previewEntity.origin = Vector(0.0f, 0.0f, 0.0f);
		g_previewEntity.angles = Vector(0.0f, 0.0f, 0.0f);
		g_previewEntity.trivial_accept = 1;

		g_previewEntity.curstate.number = 1;
		g_previewEntity.curstate.sequence = g_previewSequence;
		g_previewEntity.curstate.frame = 0.0f;
		g_previewEntity.curstate.framerate = 1.0f;
		g_previewEntity.curstate.animtime = clientTime;
		g_previewEntity.curstate.body = 0;
		g_previewEntity.curstate.skin = 0;
		g_previewEntity.curstate.scale = 1.0f;
		g_previewEntity.curstate.rendermode = 0;
		g_previewEntity.curstate.renderamt = 255;
		g_previewEntity.curstate.rendercolor.r = 255;
		g_previewEntity.curstate.rendercolor.g = 255;
		g_previewEntity.curstate.rendercolor.b = 255;
		g_previewEntity.curstate.renderfx = 0;
		g_previewEntity.curstate.health = 100;
		g_previewEntity.curstate.team = (g_target == Sakura::Preview3D::PreviewTarget::Local && g_Local.iTeam) ? g_Local.iTeam : TEAM_TT;
		g_previewEntity.curstate.msg_time = clientTime;

		if (!g_pStudio || !g_Interface.StudioDrawModel)
			return false;

		const float aspect = static_cast<float>(Sakura::Preview3D::kTextureWidth) / static_cast<float>(Sakura::Preview3D::kTextureHeight);
		constexpr float kFovY = 34.0f;
		const float distance = g_cameraDistance;

		const float yaw = g_cameraYaw;
		const float pitch = g_cameraPitch;
		const float cp = cosf(pitch);
		const Vector target = g_focusCenter;
		const Vector eye = target + Vector(cosf(yaw) * cp * distance, sinf(yaw) * cp * distance, sinf(pitch) * distance);
		const Vector worldUp(0.0f, 0.0f, 1.0f);

		float projection[16];
		float view[16];
		BuildPerspectiveMatrix(kFovY, aspect, 1.0f, 1024.0f, projection);
		BuildViewMatrix(eye, target, worldUp, view);
		memcpy(g_projectionMatrix, projection, sizeof(g_projectionMatrix));
		memcpy(g_viewMatrix, view, sizeof(g_viewMatrix));

		GLint oldViewport[4] = {};
		GLint oldScissor[4] = {};
		GLfloat oldProjection[16] = {};
		GLfloat oldModelView[16] = {};
		GLfloat oldTextureMatrix[16] = {};
		GLint oldTexture = 0;
		GLint oldProgram = 0;
		GLint oldVao = 0;
		glGetIntegerv(GL_VIEWPORT, oldViewport);
		glGetIntegerv(GL_SCISSOR_BOX, oldScissor);
		glGetFloatv(GL_PROJECTION_MATRIX, oldProjection);
		glGetFloatv(GL_MODELVIEW_MATRIX, oldModelView);
		glGetFloatv(GL_TEXTURE_MATRIX, oldTextureMatrix);
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture);
		if (p_glUseProgram)
			glGetIntegerv(kGlCurrentProgram, &oldProgram);
		if (p_glBindVertexArray)
			glGetIntegerv(kGlVertexArrayBinding, &oldVao);

		glPushAttrib(GL_ALL_ATTRIB_BITS);
		glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS);

		if (p_glUseProgram && oldProgram != 0)
			p_glUseProgram(0);
		if (p_glBindVertexArray && oldVao != 0)
			p_glBindVertexArray(0);

		p_glBindFramebuffer(kGlFramebuffer, g_fbo);
		glViewport(0, 0, Sakura::Preview3D::kTextureWidth, Sakura::Preview3D::kTextureHeight);
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_CULL_FACE);
		glDisable(GL_LIGHTING);
		glDisable(GL_FOG);
		glDisable(GL_ALPHA_TEST);
		glDisable(GL_STENCIL_TEST);
		glDisable(GL_BLEND);
		glDisable(GL_TEXTURE_GEN_S);
		glDisable(GL_TEXTURE_GEN_T);
		glDisable(GL_CLIP_PLANE0);
		glDisable(GL_CLIP_PLANE1);
		glDisable(GL_CLIP_PLANE2);
		glDisable(GL_CLIP_PLANE3);
		glDisable(GL_CLIP_PLANE4);
		glDisable(GL_CLIP_PLANE5);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glDepthMask(GL_TRUE);
		glShadeModel(GL_SMOOTH);
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glClearColor(0.125f, 0.098f, 0.149f, 1.0f);
		glClearDepth(1.0);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glMatrixMode(GL_TEXTURE);
		glLoadIdentity();
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(projection);
		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(view);

		const GetCurrentEntityFn oldGetCurrentEntity = g_pStudio->GetCurrentEntity;
		const GetViewInfoFn oldGetViewInfo = g_pStudio->GetViewInfo;
		g_pStudio->GetCurrentEntity = PreviewGetCurrentEntity;
		g_pStudio->GetViewInfo = PreviewGetViewInfo;

		const int oldForceFaceFlags = g_Studio.GetForceFaceFlags ? g_Studio.GetForceFaceFlags() : 0;
		if (g_Studio.SetForceFaceFlags)
			g_Studio.SetForceFaceFlags(STUDIO_NF_FULLBRIGHT);

		while (glGetError() != GL_NO_ERROR) {}
		cl_entity_s** engineCurrentEntitySlot = GetEngineCurrentEntitySlot();
		cl_entity_s* oldEngineCurrentEntity = nullptr;
		if (engineCurrentEntitySlot)
		{
			oldEngineCurrentEntity = *engineCurrentEntitySlot;
			*engineCurrentEntitySlot = &g_previewEntity;
		}
		g_renderingPreview = true;
		const int drawResult = g_Interface.StudioDrawModel(1);
		g_renderingPreview = false;
		if (engineCurrentEntitySlot)
			*engineCurrentEntitySlot = oldEngineCurrentEntity;
		const GLenum drawError = glGetError();

		if (g_Studio.SetForceFaceFlags)
			g_Studio.SetForceFaceFlags(oldForceFaceFlags);

		g_pStudio->GetCurrentEntity = oldGetCurrentEntity;
		g_pStudio->GetViewInfo = oldGetViewInfo;

		if (drawResult != 0)
			BuildPreviewOverlay(header);
		else
			g_overlay.valid = false;

		p_glBindFramebuffer(kGlFramebuffer, 0);
		glMatrixMode(GL_TEXTURE);
		glLoadMatrixf(oldTextureMatrix);
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(oldProjection);
		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(oldModelView);
		glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
		glScissor(oldScissor[0], oldScissor[1], oldScissor[2], oldScissor[3]);
		if (p_glBindVertexArray && oldVao != 0)
			p_glBindVertexArray(static_cast<GLuint>(oldVao));
		if (p_glUseProgram && oldProgram != 0)
			p_glUseProgram(static_cast<GLuint>(oldProgram));
		glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(oldTexture));
		glPopClientAttrib();
		glPopAttrib();

		if (!g_loggedModelReady)
		{
			g_loggedModelReady = true;
			Sakura::Log::File("[preview3d] model renderer ready (sequence %d)", g_previewSequence);
		}
		if (drawResult == 0 && !g_loggedDrawFailure)
		{
			g_loggedDrawFailure = true;
			Sakura::Log::File("[preview3d] model draw returned 0 (gl error 0x%X)", (unsigned int)drawError);
		}
		return drawResult != 0;
	}
}

void Sakura::Preview3D::RenderStudioModel()
{
	if (!g_previewEntity.model)
		return;

	if (g_target == PreviewTarget::Local)
	{
		if (cvar.visual_local_glow)
		{
			const ImRGBA glowColor = Sakura::Color::GetCustomizedColor(cvar.visual_local_glow_color, cvar.rainbow_local_glow);
			Sakura::Chams::GlowEntity(&g_previewEntity, cvar.chams_local, cvar.visual_local_glow_thickness, glowColor);
		}

		if (cvar.chams_local)
		{
			const ImRGBA chamsColor = Sakura::Color::GetCustomizedColor(cvar.chams_local_color, cvar.rainbow_chams_local);
			Sakura::Chams::TextureEntity(&g_previewEntity, cvar.chams_local, Sakura::Chams::CHAMS_NONE, chamsColor, ImRGBA(),
				Sakura::Chams::localPlayer, Sakura::Chams::localPlayerColor,
				cvar.chams_local_wireframe, cvar.chams_local_wireframe_mode,
				cvar.chams_local_wireframe_point_size, cvar.chams_local_wireframe_line_width);

			if (cvar.chams_local_wireframe)
				return;
		}
	}
	else if (g_target == PreviewTarget::World)
	{
		if (cvar.visual_world_glow)
		{
			const ImRGBA glowColor = Sakura::Color::GetCustomizedColor(cvar.visual_world_glow_color, cvar.rainbow_world_glow);
			Sakura::Chams::GlowEntity(&g_previewEntity, cvar.chams_world, cvar.visual_world_glow_thickness, glowColor);
		}

		if (cvar.chams_world)
		{
			const ImRGBA chamsColor = Sakura::Color::GetCustomizedColor(cvar.chams_world_color, cvar.rainbow_chams_world);
			const ImRGBA wallColor = Sakura::Color::GetCustomizedColor(cvar.chams_world_wall_color);
			Sakura::Chams::TextureEntity(&g_previewEntity, cvar.chams_world, cvar.chams_world_wall, chamsColor, wallColor,
				Sakura::Chams::world, Sakura::Chams::worldColor,
				cvar.chams_world_wireframe, cvar.chams_world_wireframe_mode,
				cvar.chams_world_wireframe_point_size, cvar.chams_world_wireframe_line_width);

			if (cvar.chams_world_wireframe)
				return;
		}
	}
	else
	{
		if (cvar.visual_player_glow)
		{
			const ImRGBA glowColor = Sakura::Color::GetCustomizedColor(cvar.visual_player_glow_color_tt, cvar.rainbow_glow_player_tt);
			Sakura::Chams::GlowEntity(&g_previewEntity, cvar.chams_player, cvar.visual_player_glow_thickness, glowColor);
		}

		if (cvar.chams_player)
		{
			const ImRGBA chamsColor = Sakura::Color::GetCustomizedColor(cvar.chams_player_color_tt, cvar.rainbow_chams_player_tt);
			const ImRGBA wallColor = Sakura::Color::GetCustomizedColor(cvar.chams_player_wall_color_tt);
			Sakura::Chams::TextureEntity(&g_previewEntity, cvar.chams_player, cvar.chams_player_wall, chamsColor, wallColor,
				Sakura::Chams::player, Sakura::Chams::playerColor,
				cvar.chams_player_wireframe, cvar.chams_player_wireframe_mode,
				cvar.chams_player_wireframe_point_size, cvar.chams_player_wireframe_line_width);

			if (cvar.chams_player_wireframe)
				return;
		}
	}

	oStudioRenderModel();
}

void Sakura::Preview3D::ApplyDrawState()
{
	if (!g_renderingPreview || !g_fboReady)
		return;

	if (p_glBindFramebuffer)
		p_glBindFramebuffer(kGlFramebuffer, g_fbo);
	glViewport(0, 0, Sakura::Preview3D::kTextureWidth, Sakura::Preview3D::kTextureHeight);
	glDisable(GL_SCISSOR_TEST);
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(g_projectionMatrix);
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(g_viewMatrix);
}

void Sakura::Preview3D::Render(const PreviewTarget target)
{
	if (Sakura::Unloading)
	{
		Shutdown();
		return;
	}

	g_renderingPreview = false;
	ResetForTarget(target);

	if (!bShowMenu)
		return;

	if (!EnsureFramebuffer())
	{
		g_hasPreview = false;
		g_overlay.valid = false;
		return;
	}

	g_hasPreview = RenderPreviewModel();
	if (!g_hasPreview)
		g_overlay.valid = false;
}

void Sakura::Preview3D::Shutdown()
{
	if (wglGetCurrentContext())
		ReleaseFramebuffer();
	else
	{
		g_fbo = 0;
		g_colorTexture = 0;
		g_depthRenderbuffer = 0;
		g_fboReady = false;
		g_hasPreview = false;
	}
	g_previewModel = nullptr;
	g_previewSelectionRevision = -1;
	g_loggedModelReady = false;
	g_loggedDrawFailure = false;
	g_overlay.valid = false;
	g_overlay.skeleton.clear();
	g_overlay.hitboxes.clear();
}

bool Sakura::Preview3D::IsRendering()
{
	return g_renderingPreview;
}

bool Sakura::Preview3D::HasTexture()
{
	return g_fboReady && g_hasPreview && g_colorTexture != 0;
}

unsigned int Sakura::Preview3D::GetTextureId()
{
	return static_cast<unsigned int>(g_colorTexture);
}

void Sakura::Preview3D::RotateCamera(const float deltaX, const float deltaY)
{
	g_cameraYaw -= deltaX * 0.008f;
	g_cameraPitch -= deltaY * 0.008f;
	if (g_cameraPitch < -1.0f)
		g_cameraPitch = -1.0f;
	else if (g_cameraPitch > 1.0f)
		g_cameraPitch = 1.0f;
}

void Sakura::Preview3D::ResetCamera()
{
	if (g_target == PreviewTarget::World)
	{
		g_cameraYaw = kDefaultWorldYaw;
		g_cameraPitch = kDefaultWorldPitch;
	}
	else
	{
		g_cameraYaw = kDefaultPlayerYaw;
		g_cameraPitch = kDefaultPlayerPitch;
	}
}

Sakura::Preview3D::PreviewTarget Sakura::Preview3D::GetTarget()
{
	return g_target;
}

const Sakura::Preview3D::PreviewOverlay& Sakura::Preview3D::GetOverlay()
{
	return g_overlay;
}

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

	model_t* g_previewModel = nullptr;
	int g_previewSequence = 1;
	cl_entity_s g_previewEntity = {};

	Vector g_cameraOrigin;
	Vector g_cameraRight;
	Vector g_cameraUp;
	Vector g_cameraForward;
	float g_projectionMatrix[16] = {};
	float g_viewMatrix[16] = {};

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

		static const char* const candidates[] = {
			"models/player/leet/leet.mdl",
			"models/player/gign/gign.mdl",
			"models/player.mdl",
		};

		for (const char* path : candidates)
		{
			model_t* model = g_Studio.Mod_ForName(path, false);
			if (model)
			{
				g_previewModel = model;
				Sakura::Log::File("[preview3d] loaded model %s", path);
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

	bool RenderPreviewModel()
	{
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
		g_previewEntity.curstate.team = TEAM_TT;
		g_previewEntity.curstate.msg_time = clientTime;

		if (!g_pStudio || !g_Interface.StudioDrawModel)
			return false;

		const float aspect = static_cast<float>(Sakura::Preview3D::kTextureWidth) / static_cast<float>(Sakura::Preview3D::kTextureHeight);
		constexpr float kFovY = 34.0f;
		constexpr float kDistance = 140.0f;
		constexpr float kYaw = 0.45f;
		constexpr float kPitch = 0.08f;

		const float cp = cosf(kPitch);
		// Pan to center the standing player pose inside the preview frame/overlay box.
		const Vector target(3.84f, -6.57f, -3.43f);
		const Vector eye = target + Vector(cosf(kYaw) * cp * kDistance, sinf(kYaw) * cp * kDistance, sinf(kPitch) * kDistance);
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
		g_renderingPreview = true;
		const int drawResult = g_Interface.StudioDrawModel(1);
		g_renderingPreview = false;
		const GLenum drawError = glGetError();

		if (g_Studio.SetForceFaceFlags)
			g_Studio.SetForceFaceFlags(oldForceFaceFlags);

		g_pStudio->GetCurrentEntity = oldGetCurrentEntity;
		g_pStudio->GetViewInfo = oldGetViewInfo;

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

void Sakura::Preview3D::Render()
{
	if (Sakura::Unloading)
	{
		Shutdown();
		return;
	}

	g_renderingPreview = false;

	if (!bShowMenu)
		return;

	if (!EnsureFramebuffer())
	{
		g_hasPreview = false;
		return;
	}

	g_hasPreview = RenderPreviewModel();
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
	g_loggedModelReady = false;
	g_loggedDrawFailure = false;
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

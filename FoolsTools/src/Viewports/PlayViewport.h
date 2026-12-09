#pragma once

#include <FoolsEngine.h>

namespace fe
{
	class PlayViewport
	{
	public:
		void Create();

		void RenderScene();
		void OnImGuiRender();
		void OnScenePlayStop();

		void SetScene(const AssetHandle<Scene>& scene) { m_Scene = scene; }

	private:
		AssetHandle<Scene> m_Scene;
		bool m_IsVisible = false;

		glm::vec2 m_ViewportSize = { 0, 0 };
		bool      m_VieportFocus = false;
		bool      m_VieportHover = false;
		bool m_ResizeFramebuffer = false;

		glm::vec2 m_ViewportBounds[2] = { { 0, 0 }, { 0, 0 } }; // this needs to use cameras/projects aspect ratio, not available region

		glm::vec2 mFramebufferSize = { 0, 0 };
		Render::GAPI::GID mFramebuffer;
	};
}
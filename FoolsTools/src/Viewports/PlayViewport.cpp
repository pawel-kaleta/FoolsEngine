#include "PlayViewport.h"

namespace fe
{
	void PlayViewport::Create()
	{
		FE_PROFILER_FUNC();	

		m_ViewportSize = { 1,1 };


		glm::vec<2, U32> init_size = { 200,200 };

		mFramebuffer = Render::GAPI::CreateFramebufferCmd({
			.mColorFormats =
			{
				Render::GAPI::Descriptors::Texture::Format::RGB_8,
				Render::GAPI::Descriptors::Texture::Format::R_UINT_32
			},
			.mDepthStencilFormat = Render::GAPI::Descriptors::Texture::Format::DEPTH32F_STENCIL8,
			.mDepthRange = Render::GAPI::Descriptors::Raster::DepthRange::ZeroToOne
			}, init_size.x, init_size.y);

		mFramebufferSize = init_size;
	}

	void PlayViewport::RenderScene()
	{
		FE_PROFILER_FUNC();

		if (!m_IsVisible)
			return;


		if (m_ResizeFramebuffer)
		{
			Render::GAPI::ResizeFramebufferCmd(mFramebuffer, (uint32_t)mFramebufferSize.x, (uint32_t)mFramebufferSize.y);
			m_ResizeFramebuffer = false;
		}

		auto scene_observer = m_Scene.Observe();
		Entity camera_entity = scene_observer.Get<Scene::Core>().GameplayWorld->GetEntityWithPrimaryCamera();

		if (camera_entity)
		{
			auto& camera_component = camera_entity.Get<CCamera>();
			auto& camera = camera_component.Camera;
			auto camera_transform = camera_entity.GetTransformHandle().GetGlobal();
			camera_transform.Scale = { 1.f,1.f,1.f };
			camera_transform = camera_transform + camera_component.Offset;

			Render::Integration::Director::RenderScene(scene_observer, camera, camera_transform, mFramebuffer);
		}
		else
		{
			Render::GAPI::BeginRenderpassCmd(mFramebuffer);
			Render::GAPI::ClearColorCmd(0, Render::GAPI::Descriptors::Raster::ColorMask(), Array<F32, 4>{0.1f, 0.1f, 0.1f, 0.1f});
			Render::GAPI::ClearColorCmd(1, Render::GAPI::Descriptors::Raster::ColorMask(), Array<U32, 4>{0, 0, 0, 0});
			Render::GAPI::EndRenderpassCmd();
		}
		
	}

	void PlayViewport::OnImGuiRender()
	{
		FE_PROFILER_FUNC();

		ImGui::PushStyleVar(ImGuiStyleVar_::ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		m_IsVisible = ImGui::Begin("Play");
		ImGui::PopStyleVar();

		m_VieportFocus = ImGui::IsWindowFocused();
		m_VieportHover = ImGui::IsWindowHovered();

		Application::Get().m_ImGuiLayer->BlockEvents = !(m_VieportFocus || m_VieportHover) && m_IsVisible;

		auto vidget_size = ImGui::GetContentRegionAvail();

		auto attachment_id = Render::GAPI::GetAttachmentNativeID(mFramebuffer, 0);

		ImGui::Image((void*)attachment_id, vidget_size, ImVec2{ 0, 1 }, ImVec2{ 1, 0 });

		glm::vec2 new_framebuffer_size = { vidget_size.x, vidget_size.y };
		if (mFramebufferSize != new_framebuffer_size)
		{
			// there is a bug in ImGui that is causing GetContentRegionAvail() to report wrong values in first frame
			// this is a workaround that prevents creation of framebuffer with 0 hight or with
			if (new_framebuffer_size.x == 0 || new_framebuffer_size.y == 0)
				new_framebuffer_size = { 1, 1 };

			mFramebufferSize = new_framebuffer_size;
			m_ResizeFramebuffer = true;
		}

		auto viewport_region_min = ImGui::GetWindowContentRegionMin();
		auto viewport_region_max = ImGui::GetWindowContentRegionMax();
		auto viewport_offset = ImGui::GetWindowPos();
		m_ViewportBounds[0] = { viewport_region_min.x + viewport_offset.x, viewport_region_min.y + viewport_offset.y };
		m_ViewportBounds[1] = { viewport_region_max.x + viewport_offset.x, viewport_region_max.y + viewport_offset.y };

		ImGui::End();
	}

	void PlayViewport::OnScenePlayStop()
	{
		FE_PROFILER_FUNC();

		auto camera_entity = m_Scene.Observe().Get<Scene::Core>().GameplayWorld->GetEntityWithPrimaryCamera();
		if (camera_entity)
		{
			auto& camera_component = camera_entity.Get<CCamera>();
			camera_component.Camera.SetViewportSize((uint32_t)m_ViewportSize.x, (uint32_t)m_ViewportSize.y); // ??
		}
	}
}
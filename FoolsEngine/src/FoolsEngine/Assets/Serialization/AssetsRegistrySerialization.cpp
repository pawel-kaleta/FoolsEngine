#include "AssetsRegistrySerialization.h"

#include "YAML.h"

#include "FoolsEngine/Foundation/Containers/Xar.h"

#include "FoolsEngine/Application/Project.h"

#include "FoolsEngine/Assets/Asset.h"
#include "FoolsEngine/Assets/AssetTypesList.h"
#include "FoolsEngine/Assets/AssetManager.h"
#include "FoolsEngine/TypeRegs/Assets.h"

#include <string>

namespace fe::AssetSerializer
{
	void SerializeRegistry()
	{
		Pile p;
		STD_PMR_Allocator pmr(&p);

		YAML::Emitter emitter;
		auto& reg = AssetManager::s_Instance->m_Registry;

		emitter << YAML::BeginMap;
		emitter << YAML::Key << "Masters" << YAML::Value << YAML::BeginSeq;
		auto paths_view = reg.view<ACFilepath, ACRefsCounters>();
		for (auto id : paths_view)
		{
			auto& ac_path = paths_view.get<ACFilepath>(id).Filepath;
			auto& type = reg.get<ACAssetType>(id).Type;

			emitter << YAML::BeginMap;
			emitter << YAML::Key << "Type" << YAML::Value << type.ToCString().Data;
			emitter << YAML::Key << "UUID" << YAML::Value << reg.get<ACUUID>(id).UUID;
			emitter << YAML::Key << "Filepath" << YAML::Value << ac_path.string<PMR_STRING_TEMPLATE_PARAMS>(&pmr);
			emitter << YAML::EndMap;
		}
		emitter << YAML::EndSeq;
		emitter << YAML::EndMap;

		std::ofstream fout(Project::Get()->m_AssetsPath / "AssetsRegistry.fear");
		fout << emitter.c_str();
	}

	bool DeserializeRegistry()
	{
		FE_PROFILER_FUNC();

		YAML::Node node;
		
		{
			FE_PROFILER_SCOPE("YAML::LoadFile");
			node = YAML::LoadFile((Project::Get()->m_AssetsPath / "AssetsRegistry.fear").string());
		}

		if (!node["Masters"])   return false;

		auto& reg = AssetManager::s_Instance->m_Registry;

		{
			FE_PROFILER_SCOPE("Masters");
			for (auto asset : node["Masters"])
			{
				FE_PROFILER_SCOPE("Asset");
				if (!asset["Type"])     return false;
				if (!asset["UUID"])     return false;
				if (!asset["Filepath"]) return false;

				AssetID assetID = AssetManager::GetOrCreateAssetWithUUID(asset["UUID"].as<UUID>());
				AssetManager::SetFilepath(assetID, asset["Filepath"].as<std::string>());
				reg.emplace<ACAssetType>(assetID).Type.FromString(String(asset["Type"].as<std::string>().c_str()));
				reg.emplace<ACRefsCounters>(assetID);
			}
		}

		Context->Log.FE.Info("Asset Registry deserialized"_FE);

		return true;
	}

	static void LoadMetaData_Shader()
	{
		Context->Log.FE.Error("LoadMetaData_Shader() not implemented"_FE);
		return;

		FE_PROFILER_FUNC();

		auto& reg = AssetManager::s_Instance->m_Registry;
		auto paths_view = reg.view<ACFilepath, ACRefsCounters, ACShader_Core>();
		
		for (const auto asset_id : paths_view)
		{
			
		}
	}

	static void LoadMetaData_ShadingModel()
	{
		Context->Log.FE.Error("LoadMetaData_ShadingModel() not implemented"_FE);
		return;

		FE_PROFILER_FUNC();

		auto& reg = AssetManager::s_Instance->m_Registry;
		auto paths_view = reg.view<ACFilepath, ACRefsCounters, ACShadingModel_Core>();

		for (const auto asset_id : paths_view)
		{
		}
	}

	static void LoadMetaData_Texture2D()
	{
		FE_PROFILER_FUNC();

		auto& reg = AssetManager::s_Instance->m_Registry;
		auto paths_view = reg.view<ACFilepath, ACRefsCounters, ACTexture2D_Core>();
		auto& filepath = Project::Get()->m_AssetsPath;

		for (const auto asset_id : paths_view)
		{
			FE_PROFILER_SCOPE("Asset");

			auto source = filepath / paths_view.get<ACFilepath>(asset_id).Filepath;

			YAML::Node node = YAML::LoadFile(source.string());

			Render::GAPI::Descriptors::Texture::Spec mSpecification;
			auto& spec = reg.get<Texture2D::Core>(asset_id).mSpecification;
			spec.mDimentions.x = node["Width"].as<UInt>();
			spec.mDimentions.y = node["Height"].as<UInt>();
			auto format = node["Format"].as<std::string>();
			spec.mFormat.FromString(String(format.c_str(), format.size() + 1));
			spec.mLayerCount = 1;
			spec.mType = Render::GAPI::Descriptors::Texture::Type::Texture2D;
			spec.CalculateMipCount();

			auto& source_path = reg.emplace<ACSourceFilepath>(asset_id);
			source_path.Filepath = node["Source Filepath"].as<std::string>();
		}
	}

	static void LoadMetaData_Material()
	{
		FE_PROFILER_FUNC();

		auto& reg = AssetManager::s_Instance->m_Registry;
		auto paths_view = reg.view<ACFilepath, ACRefsCounters, ACMaterial_Core>();
		auto& filepath = Project::Get()->m_AssetsPath;

		for (const auto asset_id : paths_view)
		{
			const auto& source = filepath / paths_view.get<ACFilepath>(asset_id).Filepath;

			YAML::Node node = YAML::LoadFile(source.string());

			auto uuid_node = node["UUID"];
			if (uuid_node) // Base Assets don't have UUID in their file
			{
				FE_CORE_ASSERT(reg.get<ACUUID>(asset_id).UUID != node["UUID"].as<UUID>(), "Not machting UUID in asset and its serialized node!");
			}
			else
			{
				Context->Log.FE.Warn("Missing UUID in Material serialized node"_FE);
			}

			const auto& shading_model_node = node["Shading Model"];
			const auto& data_size_node = node["Uniforms Data Size"];
			const auto& uniforms_node = node["Uniforms"];
			const auto& textures_node = node["Textures"];

			if (!shading_model_node ||
				!data_size_node ||
				!uniforms_node ||
				!textures_node)
			{
				FE_CORE_ASSERT(false, "Ill defined material");
			}

			auto shading_model_UUID = shading_model_node.as<UUID>();
			auto shadingModelID = AssetManager::GetOrCreateAssetWithUUID(shading_model_UUID);

			AssetObserver sm_observer(shadingModelID);
			Material::MakeMaterial(asset_id, sm_observer);
			auto& sm_core = sm_observer.Get<ShadingModel::Core>();
			auto& core = paths_view.get<Material::Core>(asset_id);

			FE_CORE_ASSERT(data_size_node.as<UInt>() != 0, "Uniforms deserialization not implemented!");
			//LoadUniforms(uniforms_node, core.UniformsData, sm_core.Uniforms);

			auto& texture_slots = sm_core.TextureSlots;
			auto source_filepath = filepath.parent_path();

			LoadTextures(textures_node, core.TextureIDs, sm_core.TextureSlots, source_filepath, assetID);

			return true;
		}
	}

	void LoadMetaData()
	{
		FE_PROFILER_FUNC();

		FE_PROFILER_FUNC();

		auto& reg = AssetManager::s_Instance->m_Registry;
		auto paths_view = reg.view<ACFilepath, ACRefsCounters>();

		for (const auto asset_id : paths_view)
		{
			auto& type = reg.get<ACAssetType>(asset_id).Type;

			switch (type)
			{
			case AssetType::Texture2D:		   Texture2D::EmplaceCore(asset_id);	break;
			case AssetType::Shader:			      Shader::EmplaceCore(asset_id);	break;
			case AssetType::ShadingModel:	ShadingModel::EmplaceCore(asset_id);	break;
			case AssetType::Material:		    Material::EmplaceCore(asset_id);	break;
			case AssetType::Mesh:			        Mesh::EmplaceCore(asset_id);	break;
			case AssetType::RenderMesh:		  RenderMesh::EmplaceCore(asset_id);	break;
			case AssetType::Model:			       Model::EmplaceCore(asset_id);	break;
			case AssetType::Scene:			       Scene::EmplaceCore(asset_id);	break;
			default:
				FE_CORE_ASSERT(false, "Unrecognised asset type when emplacing cores");
			}
		}

		// order important becouse of cross dependencies between assets
		LoadMetaData_Shader();
		LoadMetaData_ShadingModel();
		LoadMetaData_Texture2D();
		LoadMetaData_Material();
		LoadMetaData_Mesh();
		LoadMetaData_RenderMesh();
		LoadMetaData_Model();
		LoadMetaData_Scene();

		Context->Log.FE.Info("Assets' meta data loaded"_FE);
	}
}
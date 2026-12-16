#pragma once

#include "Material.h"

#include "FoolsEngine/Foundation/Containers/Splice.h"

#include "FoolsEngine/Foundation/Utils/Core.h"
#include "FoolsEngine/Foundation/Utils/BitOperations.h"

#include "FoolsEngine/Assets/Asset.h"
#include "FoolsEngine/Assets/AssetHandle.h"
#include "FoolsEngine/Assets/AssetInterface.h"

#include <glm/glm.hpp>

namespace YAML { class Emitter; class Node; }

namespace fe
{
	namespace Render::Representation::Vertex
	{
		namespace GPU
		{
			struct alignas(16) Position
			{
				GAPI::std140_float x;
				GAPI::std140_float y;
				GAPI::std140_float z;
				GAPI::std140_float Padding;
			};

			struct alignas(16) Params
			{
				GAPI::std140_float Normal_x;
				GAPI::std140_float Normal_y;
				GAPI::std140_float Normal_z;
				GAPI::std140_float Tangent_x;
				GAPI::std140_float Tangent_y;
				GAPI::std140_float Tangent_z;
				GAPI::std140_float UV_x;
				GAPI::std140_float UV_y;
			};
		}

		namespace CPU
		{
			struct alignas(16) Position
			{
				glm::vec3 Position;
			};

			struct alignas(16) Params
			{
				glm::vec3 Position;
				glm::vec3 Normal;
				glm::vec3 Tangent;
				glm::vec2 UV0;
			};
		}

	}

	struct ACMesh_Core final : public AssetComponent
	{
		U32 mVertexCount;
		U32 mIndexCount;
		
		void Init()
		{
			mVertexCount = 0;
			mIndexCount = 0;
		}

		UInt DataSize() const
		{
			UInt result = 0;
			result += mVertexCount * sizeof(Render::Representation::Vertex::CPU::Position);
			result += mVertexCount * sizeof(Render::Representation::Vertex::CPU::Params);
			result += mIndexCount * sizeof(U32);
			return result;
		}
	};

	class Mesh : public Asset
	{
	public:
		static constexpr AssetType GetTypeStatic() { return AssetType::Mesh; }
		static constexpr const char* GetMetaFileExtension() { return ".femesh"; }
		static void EmplaceCore(AssetID assetID) { AssetManager::s_Instance->m_Registry.emplace<ACMesh_Core>(assetID).Init(); }

		using Core = ACMesh_Core;
	};
}
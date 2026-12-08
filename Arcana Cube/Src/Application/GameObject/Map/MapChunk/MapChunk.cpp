#include "MapChunk.h"
#include "../MapBlock/MapBlock.h"
#include "../../../../Framework/Direct3D/KdGLTFLoader.h"

std::shared_ptr<KdGLTFModel> MapChunk::s_spBlockGltf  = nullptr;
std::shared_ptr<KdModelData> MapChunk::s_spBlockModel = nullptr;

MapChunk::MapChunk()
{
	// 最初の1回だけ読む
	if (s_spBlockGltf) { return; }

	const int fullIndex = static_cast<int>(MapBlock::Shape::Full);
	const char* path	= MapBlock::kModelPaths[fullIndex];

	s_spBlockGltf = KdLoadGLTFModel(path);

	s_spBlockModel = std::make_shared<KdModelData>();
	s_spBlockModel->Load(path);
}

void MapChunk::AddBlock(const Math::Matrix& blockWorld)
{
	for (const auto& node : s_spBlockGltf->Nodes)
	{
		if (!node.IsMesh) { continue; }
		
		// 名前にCOLを含むノードは当たり判定用なので描かない
		if (node.Name.find("COL") != std::string::npos) { continue; }

		const Math::Matrix nodeToWorld = node.WorldTransform * blockWorld;

		for (const auto& subset : node.Mesh.Subsets)
		{
			auto& materialFaces = m_facesByMaterial[subset.MaterialNo];

			for (UINT faceOffset = 0; faceOffset < subset.FaceCount; ++faceOffset)
			{
				const KdMeshFace& face = node.Mesh.Faces[subset.FaceStart + faceOffset];

				// 三角形の3頂点を、そのまま新しい頂点として追加する
				for (const UINT vertexIndex : face.Idx)
				{
					KdMeshVertex vertex = node.Mesh.Vertices[vertexIndex];

					vertex.Pos = Math::Vector3::Transform(vertex.Pos, nodeToWorld);

					// 拡大が掛かるので、法線と接線は長さを1に戻す
					vertex.Normal = Math::Vector3::TransformNormal(vertex.Normal, nodeToWorld);
					vertex.Normal.Normalize();
					vertex.Tangent = Math::Vector3::TransformNormal(vertex.Tangent, nodeToWorld);
					vertex.Tangent.Normalize();

					m_vertices.push_back(vertex);
				}

				const UINT firstIndex = static_cast<UINT>(m_vertices.size()) - kVerticesPerTriangle;

				KdMeshFace newFace;
				newFace.Idx[0] = firstIndex;
				newFace.Idx[1] = firstIndex + 1;
				newFace.Idx[2] = firstIndex + 2;
				materialFaces.push_back(newFace);
			}
		}
	}
}

void MapChunk::Build()
{
	if (m_facesByMaterial.empty()) { return; }

	std::vector<KdMeshFace>   faces;
	std::vector<KdMeshSubset> subsets;

	// マテリアル番号の小さい順に、面を1本の配列へ並べ直し、サブセット(区切り)を作る
	for (const auto& [materialNo, materialFaces] : m_facesByMaterial)
	{
		KdMeshSubset subset;
		subset.MaterialNo = materialNo;
		subset.FaceStart  = static_cast<UINT>(faces.size());
		subset.FaceCount  = static_cast<UINT>(materialFaces.size());
		subsets.push_back(subset);

		faces.insert(faces.end(), materialFaces.begin(), materialFaces.end());
	}

	m_spMesh = std::make_shared<KdMesh>();
	m_spMesh->Create(m_vertices, faces, subsets, false);

	// 位置をチャンクの中心にする
	SetPos(m_spMesh->GetBoundingSphere().Center);

	// GPUに転送済みなので、溜めたデータはclear
	m_vertices.clear();
	m_facesByMaterial.clear();
}

void MapChunk::DrawUnLit()
{
	if (!m_spMesh) { return;}

	auto& standardShader = KdShaderManager::Instance().m_StandardShader;

	standardShader.SetFaceShade(MapBlock::kFaceShade);
	standardShader.DrawMesh(m_spMesh.get(), Math::Matrix::Identity,
		s_spBlockModel->GetMaterials(), kWhiteColor, Math::Vector3::Zero);
	standardShader.SetFaceShade(0.0f);
}

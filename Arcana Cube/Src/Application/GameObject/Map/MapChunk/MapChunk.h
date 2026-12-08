#pragma once

// 1つのメッシュにまとめて描くクラス
class MapChunk :public KdGameObject
{
public:

	// 1チャンクのセル数(XとZ方向それぞれ)
	static constexpr int kChunkCells = 8;

	// ブロックモデル(1辺1m)の拡大率(1セルの大きさと同じ)
	static constexpr float kBlockScale = 8.0f;

	MapChunk();
	~MapChunk() override{}

	// ブロック1個ぶんの三角形を、位置を反映して溜める
	void AddBlock(const Math::Matrix& blockWorld);

	// 溜めた頂点と面から、描画用メッシュを作る
	void Build();

	void DrawUnLit() override;

private:

	static constexpr UINT kVerticesPerTriangle = 3;

	// 全チャンクで共有する。頂点を取るためのデータと、マテリアルを持つモデル
	static std::shared_ptr<KdGLTFModel> s_spBlockGltf;
	static std::shared_ptr<KdModelData> s_spBlockModel;

	std::vector<KdMeshVertex> m_vertices;

	// マテリアル番号ごとの面(キーがマテリアル番号。番号の小さい順に並ぶ)
	std::map<UINT, std::vector<KdMeshFace>> m_facesByMaterial;

	std::shared_ptr<KdMesh>   m_spMesh = nullptr;
};
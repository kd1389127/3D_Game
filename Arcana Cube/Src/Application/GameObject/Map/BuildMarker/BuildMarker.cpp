#include "BuildMarker.h"
#include "../../Block/BlockGridManager.h"
#include "../../Weapon/Magicwand/Magicwand.h"

void BuildMarker::Init(const Math::Vector3& pos)
{
	m_spModel = std::make_shared<KdModelData>();
	m_spModel->Load(kModelPath);

	// 座標が少しずれていても、マスの中心にそろえる
	m_cellPos = BlockGridManager::Instance().SnapToGrid(pos);

	// 当たり判定は作らない(弾や狙いのレイを邪魔しないため)
	m_mWorld = Math::Matrix::CreateScale(kScale)
		* Math::Matrix::CreateTranslation(m_cellPos);
}

void BuildMarker::Update()
{
	if (m_isDone) { return; }

	// 一度でもブロックが置かれたら、目印の役目は終わり
	if (BlockGridManager::Instance().IsOccupied(m_cellPos))
	{
		m_isDone = true;
		return;
	}

	// 角度を進め続け、1周したら戻す
	m_angle += kBlinkSpeed;
	if (m_angle > DirectX::XM_2PI)
	{
		m_angle -= DirectX::XM_2PI;
	}
}

void BuildMarker::DrawUnLit()
{
	if (!m_spModel || m_isDone) { return; }

	// プレビューがこのマスに重なっている間だけ隠す
	const auto magicwand = m_wpMagicwand.lock();
	if (magicwand && magicwand->IsPreviewAt(m_cellPos)) { return; }

	// sinは-1〜1なので、0〜1に直してから濃さにする
	const float rate = (sinf(m_angle) + 1.0f) * 0.5f;
	const float alpha = kMinAlpha + (kMaxAlpha - kMinAlpha) * rate;
	const Math::Color color(1.0f, 1.0f, 1.0f, alpha);

	// 半透明用のブレンドに切り替えて描き、元に戻す
	KdShaderManager::Instance().ChangeBlendState(KdBlendState::Alpha);
	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld, color);
	KdShaderManager::Instance().UndoBlendState();
}
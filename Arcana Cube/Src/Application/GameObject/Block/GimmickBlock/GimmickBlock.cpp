#include "GimmickBlock.h"

#include "../../../Scene/SceneManager.h"

void GimmickBlock::Init(const Math::Vector3& pos)
{
	if (!m_spModel)
	{
		m_spModel = std::make_shared<KdModelWork>();
		m_spModel->SetModelData("Asset/Models/Block/GimmickBlock/GimmickBlock.gltf");
	}

	if (!m_pDebugWire)
	{
		m_pDebugWire = std::make_unique<KdDebugWireFrame>();
	}

	if (!m_pCollider)
	{
		m_pCollider = std::make_unique<KdCollider>();

		// NormalBlockと同じ構成：壁用(横押し出し)と地面用(上に乗る判定)を分けて登録
		DirectX::BoundingBox wallBox;
		wallBox.Center = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
		wallBox.Extents = DirectX::XMFLOAT3(0.5f, 0.5f, 0.5f);
		m_pCollider->RegisterCollisionShape("BlockWall", wallBox, KdCollider::TypeBump);

		DirectX::BoundingBox groundBox;
		groundBox.Center = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
		groundBox.Extents = DirectX::XMFLOAT3(0.51f, 0.51f, 0.51f);
		m_pCollider->RegisterCollisionShape("BlockGround", groundBox, KdCollider::TypeGround);
	}

	m_startPos = pos;
	SetPos(pos);
	SetScale(8.0f);
}

void GimmickBlock::Update()
{
	// 持ち上げ量を、目標へ1フレームに最大0.15ずつ近づける
	constexpr float kRideSpeed = 0.15f;
	m_rideCurrent += std::clamp(m_rideTarget - m_rideCurrent, -kRideSpeed, kRideSpeed);

	constexpr float gravity = 0.04f;
	constexpr float maxSpeed = 3.0f;
	constexpr float halfSize = BlockGridManager::GridSize * 0.5f;

	// 持ち運び中は、位置をBlockGrabber側が決めているので落下処理はしない
	// 代わりに、離したら止まる位置を調べておく(置く位置の表示用)
	if (m_isCarried)
	{
		++m_bobTimer;

		float groundY = 0.0f;
		m_hasLanding = FindGroundY(GetPos(), kLandSearchRange, groundY);
		m_landingY = groundY + halfSize;
		return;
	}

	m_fallSpeed = std::min(m_fallSpeed + gravity, maxSpeed);

	Math::Vector3 pos = GetPos();

	float landY = 0.0f;
	const bool landed = FindGroundY(pos, halfSize + m_fallSpeed, landY);	// 中心から足元＋今フレームに落ちる分

	if (landed)
	{
		// 着地音：ある程度の勢いで落ちてきた時だけ鳴らす(リセットする前の落下速度を見る)
		constexpr float kLandSeSpeed = 0.5f;
		if (m_fallSpeed > kLandSeSpeed)
		{
			auto se = KdAudioManager::Instance().Play("Asset/Sounds/SE/Gimmick/GimmickBlock.wav", false);
			if (se)
			{
				se->SetVolume(0.2f);
			}
		}

		// 地面の上にぴったり乗せて、落下速度をリセット
		pos.y = landY + halfSize;
		m_fallSpeed = 0.0f;
	}
	else
	{
		pos.y -= m_fallSpeed;
	}

	// 奈落に落ちたら初期位置に戻す(詰み防止)
	if (pos.y < m_startPos.y - 200.0f)
	{
		ResetToStartPos();
		return;
	}

	SetPos(pos);
}

void GimmickBlock::DrawLit()
{
	if (!m_spModel) return;

	// 持っている間だけ、ふわふわ浮かせて描く(見た目だけで、判定の位置は動かさない)
	float bobOffset = 0.0f;
	if (m_isCarried)
	{
		// (1 - cos) / 2 は 0→1→0 と動く。掴んだ瞬間は0なので、ぴょんと跳ねない
		bobOffset = (1.0f - cosf(m_bobTimer * kBobSpeed)) * 0.5f * kBobHeight;
	}

	// スイッチの持ち上げ量(m_rideCurrent)と、浮く動きを足して描く
	const Math::Matrix drawMat = m_mWorld * Math::Matrix::CreateTranslation(0.0f, m_rideCurrent + bobOffset, 0.0f);
	
	// 着地点から本体までの高さ(地面にすれすれなら0に近い)
	const float heightAboveLanding = GetPos().y - m_landingY;

	// 0(消す)～1(通常の濃さ)にする
	float ghostFade = (heightAboveLanding - kGhostFadeEnd) / kGhostFadeRange;
	ghostFade = std::clamp(ghostFade, 0.0f, 1.0f);

	// 持っている間、離したら止まる位置に、透けたブロックを出す
	if (m_isCarried && m_hasLanding && ghostFade > 0.0f)
	{
		// 先に少し縮めてから、いつもの位置・向きにする(縮める基準はブロックの中心)
		Math::Matrix ghostMat = Math::Matrix::CreateScale(kGhostScale) * m_mWorld;
		ghostMat.Translation(Math::Vector3(GetPos().x, m_landingY, GetPos().z));	// 高さだけ落ちた先にする

		const Math::Color ghostColor(0.4f, 1.0f, 0.4f, kGhostMaxAlpha * ghostFade);	// 緑で半透明(近いほど薄く)
		KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, ghostMat, ghostColor);
	}

	if (m_isGrabTargeted)
	{
		m_blinkTimer++;
		float blink = (sinf(m_blinkTimer * 0.1f) * 0.5f + 0.5f);
		Math::Color grabColor(0.4f + blink * 0.3f, 1.0f, 0.4f + blink * 0.3f, 1.0f);
		KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, drawMat, grabColor);
		return;
	}

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, drawMat);
}

void GimmickBlock::SetCarried(bool isCarried)
{
	m_isCarried = isCarried;
	m_fallSpeed = 0.0f;			// 掴んだ/離した瞬間は落下速度をリセット

	if (isCarried)
	{
		m_rideTarget  = 0.0f;
		m_rideCurrent = 0.0f;
		m_bobTimer	  = 0;
	}

	if (m_pCollider)
	{
		m_pCollider->SetEnableAll(!isCarried);
	}
}

void GimmickBlock::ResetToStartPos()
{
	SetPos(m_startPos);
	m_fallSpeed = 0.0f;	// 落下の勢いを残すと、戻った瞬間に落ち始めてしまう
}

bool GimmickBlock::FindGroundY(const Math::Vector3& pos, float range, float& outY) const
{
	constexpr float footInset = 3.0f;	// 足元の4隅のレイを、中心から少し内側にずらす量
	constexpr float nearXZ = 10.0f;		// 横：足元レイのずれ3 + ブロックの半分4 より余裕を見て10
	const float nearY = range + BlockGridManager::GridSize;	// 縦：レイの長さ + ブロック1個分

	// 近くのオブジェクトだけ先に絞る
	std::vector<KdGameObject*> nearObjs;
	nearObjs.reserve(32);
	for (auto& obj : SceneManager::Instance().GetObjList())
	{
		if (obj.get() == this) continue;

		const Math::Vector3 d = obj->GetPos() - pos;
		if (fabsf(d.x) > nearXZ || fabsf(d.z) > nearXZ || fabsf(d.y) > nearY) continue;

		nearObjs.push_back(obj.get());
	}

	// 足元(中心＋4隅の計5本)から真下にレイを飛ばして、一番高い地面を探す
	const float offX[5] = { 0.0f,  footInset, -footInset,  footInset, -footInset };
	const float offZ[5] = { 0.0f,  footInset,  footInset, -footInset, -footInset };

	bool found = false;
	float topY = -FLT_MAX;
	std::list<KdCollider::CollisionResult> resultList;

	for (int i = 0; i < 5; ++i)
	{
		KdCollider::RayInfo ray;
		ray.m_pos = pos + Math::Vector3(offX[i], 0.0f, offZ[i]);
		ray.m_dir = Math::Vector3::Down;
		ray.m_range = range;
		ray.m_type = KdCollider::TypeGround;

		for (KdGameObject* obj : nearObjs)
		{
			resultList.clear();
			if (!obj->Intersects(ray, &resultList)) continue;

			for (auto& ret : resultList)
			{
				if (ret.m_hitPos.y > topY)
				{
					topY = ret.m_hitPos.y;
					found = true;
				}
			}
		}
	}

	outY = topY;
	return found;
}

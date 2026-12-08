#include "Cage.h"
#include "../Switch/Switch.h"
#include "../../../Block/BlockGridManager.h"

static std::shared_ptr<KdSoundInstance> s_spcageSe;	// 檻の音(全Cage共通で1つ)

// 全部のスイッチがオンの間だけ開く(スイッチ1個なら { sw } と渡す)
void Cage::Init(const std::vector<std::shared_ptr<Switch>>& switches, 
	const Math::Vector3& basePos, const Math::Vector3& scale, 
	float maxHeight, float speed, float yawDeg)
{
	m_switches = switches;
	m_basePos = basePos;
	m_maxHeight = maxHeight;
	m_speed = speed;

	if (!m_spModel)
	{
		m_spModel = std::make_shared<KdModelWork>();
		m_spModel->SetModelData("Asset/Models/Map/Cage1/Cage1.gltf");
	}

	if (!m_pCollider)
	{
		m_pCollider = std::make_unique<KdCollider>();

		// 幅と厚みは見た目に合わせ、高さだけ極端に長くして、上から入れないようにする
		// (モデルの高さ1が57倍されるので、Extents.yの9だと足元から約1,000の高さになる)
		DirectX::BoundingBox wallBox;
		wallBox.Center = DirectX::XMFLOAT3(0.0f, 9.0f, 0.0f);
		wallBox.Extents = DirectX::XMFLOAT3(0.5f, 9.0f, 0.1f);
		m_pCollider->RegisterCollisionShape("CageWall", wallBox, KdCollider::TypeBump);
	}


	// ここからCage::Initの最後に追加
	// 檻の中のマスにも、魔法ブロックを置かせない
	// 当たり判定の半分の大きさ(ローカル)：幅0.5×scale.x、厚み0.1×scale.z
	const float yawRad = DirectX::XMConvertToRadians(yawDeg);
	const float lx = 0.5f * scale.x;
	const float lz = 0.1f * scale.z;

	// 回転後の「ワールドで見た半分の大きさ」(Y回転だけなので、cosとsinの絶対値で足せばよい)
	const float hx = fabsf(cosf(yawRad)) * lx + fabsf(sinf(yawRad)) * lz;
	const float hz = fabsf(sinf(yawRad)) * lx + fabsf(cosf(yawRad)) * lz;

	// マスの「中心」で判定するので、マスの半分(4)だけ広げておく
	constexpr float cellHalf = BlockGridManager::GridSize * 0.5f;
	BlockGridManager::Instance().AddForbiddenZone(
		Math::Vector3(basePos.x - hx - cellHalf, basePos.y - cellHalf, basePos.z - hz - cellHalf),
		Math::Vector3(basePos.x + hx + cellHalf, basePos.y + scale.y + cellHalf, basePos.z + hz + cellHalf));

	// 檻が立っている範囲(開いていても、ここにはブロックを入れさせない)
	m_zoneMin = Math::Vector3(basePos.x - hx, basePos.y, basePos.z - hz);
	m_zoneMax = Math::Vector3(basePos.x + hx, basePos.y + scale.y, basePos.z + hz);

	// 魔法ブロックはマスの「中心」で判定するので、マスの半分(4)だけ広げて登録
	const Math::Vector3 margin(cellHalf, cellHalf, cellHalf);
	BlockGridManager::Instance().AddForbiddenZone(m_zoneMin - margin, m_zoneMax + margin);

	Math::Matrix scaleMat = Math::Matrix::CreateScale(scale);
	Math::Matrix rotMat = Math::Matrix::CreateRotationY(DirectX::XMConvertToRadians(yawDeg));
	Math::Matrix transMat = Math::Matrix::CreateTranslation(basePos);

	m_mWorld = scaleMat * rotMat * transMat;
}

void Cage::Update()
{
	// 全部のスイッチがオンのときだけ開く
	// 最初は「開く」と仮定して、1つでもオフのスイッチがあれば「閉じる」に変える
	bool active = !m_switches.empty();
	for (auto& sw : m_switches)
	{
		if (!sw || !sw->IsActive())
		{
			active = false;
			break;
		}
	}

	// 踏まれている間は待ち時間を満タンにし、離れたら減らす。０で閉まる
	if (active)
	{
		m_closeDelay = kCloseDelayFrames;
	}
	else if (m_closeDelay > 0)
	{
		--m_closeDelay;
	}
	const bool isOpening = (m_closeDelay > 0); // 待ち時間も「開いたまま」として扱う

	// 開閉が始まった瞬間だけ鳴らす
	if (isOpening != m_wasActive)
	{
		m_wasActive = isOpening;

		// 檻は複数(extraCages)が同時に動くので、すでに鳴っていたら重ねて鳴らさない
		if (!s_spcageSe || !s_spcageSe->IsPlaying())
		{
			s_spcageSe = KdAudioManager::Instance().Play("Asset/Sounds/SE/Gimmick/Cage.wav", false);
			if (s_spcageSe)
			{
				s_spcageSe->SetVolume(0.35f);
				s_spcageSe->SetPitch(isOpening ? 0.0f : -0.3f);	// 閉じる時は低くして、開く音と区別する
			}
		}
	}

	float target = m_maxHeight;
	if (!isOpening) { target = 0.0f; }

	// 1フレームごとにm_speed分だけ近づける(DeltaTimeは使わない、他クラスと同じ固定フレーム前提の書き方)
	if (m_currentHeight < target)
	{
		m_currentHeight = std::min(m_currentHeight + m_speed, target);
	}
	else if (m_currentHeight > target)
	{
		m_currentHeight = std::max(m_currentHeight - kCloseSpeed, target);	
	}

	Math::Vector3 pos = m_basePos;
	pos.y += m_currentHeight;
	SetPos(pos);

	// 完全に上がりきったら通行できるよう当たり判定を無効化、
	// 下がっている間(閉じている間)は有効化する
	if (m_pCollider)
	{
		// プレイヤーが下をくぐれる高さ(身長10＋余裕2)。全開まで待たずに判定を消す
		static constexpr float kPassHeight = 12.0f;

		// maxHeightがそれより低いMapでも消えるように、小さい方を使う
		const float passHeight = std::min(kPassHeight, m_maxHeight);

		const bool canPass = (m_currentHeight >= passHeight);
		m_pCollider->SetEnableAll(!canPass);
	}
}

void Cage::DrawLit()
{
	if (!m_spModel) return;

	KdShaderManager::Instance().m_StandardShader.DrawModel(*m_spModel, m_mWorld);
}

bool Cage::OverlapsZone(const Math::Vector3& center, float half) const
{
	// X・Y・Zの3軸すべてで範囲が重なっている時だけ「重なり」
	const bool overlapX = center.x + half > m_zoneMin.x && center.x - half < m_zoneMax.x;
	const bool overlapY = center.y + half > m_zoneMin.y && center.y - half < m_zoneMax.y;
	const bool overlapZ = center.z + half > m_zoneMin.z && center.z - half < m_zoneMax.z;

	return overlapX && overlapY && overlapZ;
}

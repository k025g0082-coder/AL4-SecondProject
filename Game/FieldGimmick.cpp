#include "FieldGimmick.h"
#include  <misc/cpp/imgui_stdlib.h>
#include <imgui_internal.h>

#include "Field.h"

// ギミックの種類名
const char* FieldGimmick::GimmickTypeName[(int)GimmickType::count] = {
	"Switch",
	"Door",
	"Goal"
};


// 基底
void FieldGimmick::Initialize()
{
	//
}

void FieldGimmick::Update()
{
	FieldObject::Update();
}
void FieldGimmick::Draw(Camera& camera)
{
	FieldObject::Draw(camera);
}


void GimmickSwitch::Update()
{
	FieldGimmick::Update();

	// 押されたときの
	if (isPush_) {
		pushScaleYEase.Step();
		worldTransform.scale_.y = pushScaleYEase.getEasingNum();
		aabb_.height_ = pushScaleYEase.getEasingNum();
	}

	// しかけ発動
	if (!isProcess_ && pushScaleYEase.getIsFinished()) {

		// なんかエフェクト

		// Field側からインスタンスのマップもらって登録したuniqueIDの全ての発火された関数を実行
		for (uint32_t id : processIDs_) {

			auto* it = Field::GetUniqueIdToFieldObject(id);
			if (!it) continue; // ★ 未登録ならスキップ
			
			FieldGimmick* gimmick = dynamic_cast<FieldGimmick*>(it);

			/* 相手側の発火された関数を実行 */
 			gimmick->ByTriggerGimmick(this);

		}

		isProcess_ = true;

	}

}
void GimmickSwitch::Draw(Camera& camera)
{
	FieldGimmick::Draw(camera);
}

void GimmickSwitch::ImGuiView()
{
#ifdef USE_IMGUI
	FieldObject::BeginImGui();


	ImGui::Text("processIDs: ");
	ImGui::Separator();

	static int v;
	ImGui::InputInt("type: ", &v);

	ImGui::SameLine();

	// 新規ID 追加
	if (ImGui::Button("Add")) {
		AddID((uint32_t)v);
	}
	ImGui::Separator();

	// 連携してるのを表示
	for (auto& id : processIDs_) {
		ImGui::Text("%d,",id);
	}





	FieldObject::EndImGui();
#endif
}

void GimmickSwitch::onCollisionToPlayer(Player* player, CollisionResult result)
{
	(void)player;
	(void)result;

	if (isPush_)return;

	// もし上から踏まれた
	if (!result.isGrounded) return;

	// おされたアニメ開始
	pushScaleYEase.Start(EasingVec::EASE_None, 10.0f, 1.0f, 0.0f);

	isPush_ = true;
}


void GimmickGoal::Update()
{
	FieldGimmick::Update();

}
void GimmickGoal::Draw(Camera& camera)
{
	FieldGimmick::Draw(camera);
}

void GimmickGoal::onCollisionToPlayer(Player* player)
{
	player;
}


void GimmickDoor::Update()
{
	FieldGimmick::Update();

	// 開けるアニメ
	if (openPositionEase.getIsEasing()) {
		openPositionEase.Step();
		worldTransform.translation_.y = openPositionEase.getEasingNum();
	}
}

void GimmickDoor::Draw(Camera& camera)
{
	FieldGimmick::Draw(camera);
}

/* 
	他のギミックから発火された際
*/
void GimmickDoor::ByTriggerGimmick(FieldGimmick* gimmick)
{

	GimmickType subType = static_cast<GimmickType>(gimmick->GetSubId());

	switch (subType) {
	case GimmickType::kSwitch:

		// 開けるアニメ開始 - 適当にY方向に移動
		openPositionEase.Start(EasingVec::EASE_OutSine, 20.0f, worldTransform.translation_.y, worldTransform.translation_.y - 5.0f);

		break;
	}

}

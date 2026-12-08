#include "FieldObject.h"
#include "FieldGimmick.h"

#include "ImGuiManager.h"

#include "Player.h"
#include "Enemy.h"
#include "FieldItem.h"

#include "Collision.h"

#include "Editor.h"


// フィールドの種類名
const char* FieldObject::fieldObjectTypeName[(int)Type::count] = {
	"null",

	"Player",

	"Block",
	"Gimmick",
	"Item",
	"Enemy",

};

bool  FieldObject::isPause_ = false;

//
void FieldObject::Initialize()
{

	// なんかあれば

}
void FieldObject::Update()
{

	GameObject::Update();

}
void FieldObject::Draw(Camera& camera)
{

	GameObject::Draw(camera);

}

void FieldObject::Collision(FieldObject* a, FieldObject* b)
{
	// どっちもTrueなら押し戻す(ブロック判定)
	bool push = a->isCollisionBlock_ && b->isCollisionBlock_;

	CollisionResult result = ResolveAABBCollision( a->GetAABB(), a->GetWorldTransform().translation_, b->GetAABB(),push);

	// 接触していれば
	if (result.isCollision) {
		a->onCollision(b, result);
		b->onCollision(a, result);
	}

}

void FieldObject::CollisionToAllBlock()
{
	//
	collisionResult_ = { false, false, false, false };


	auto* layerNames_ = Editor::GetAlignHierarchyLayerNames();

	/* レイヤー名一覧から取得 */
	for (std::string name : *layerNames_) {

		/* ヒエラルキ内の、シーン内の連携された全てのとAABB */
		for (auto& hierarchy : Editor::GetHierarchyModelLayer(name)) {

			if (hierarchy->type_ != HierarchyType::kModel)
				continue;

			auto* model = dynamic_cast<ModelNode*>(hierarchy);

			if (model->gameObject_ == nullptr) continue;
			if (model->gameObject_ == this) continue;//


			auto type = model->gameObject_->GetId();
			if (type != (uint32_t)FieldObject::Type::kBlock) continue;// ブロックじゃなければReturn

			// FieldObjectのAABBを取得
			const AABB& targetAABB = model->gameObject_->GetAABB();

			// AABB同士の衝突判定と押し戻し処理
			CollisionResult collisionResult = ResolveAABBCollision(aabb_, worldTransform.translation_, targetAABB, true);

			/* 結果を論理和 (OR) で積み重ねてく */
			collisionResult_.isGrounded |= collisionResult.isGrounded;
			collisionResult_.hitCeiling |= collisionResult.hitCeiling;
			collisionResult_.hitWall |= collisionResult.hitWall;

		}
	}

}

void FieldObject::ImGuiView()
{
	BeginImGui();
	EndImGui();
}

void FieldObject::BeginImGui()
{
#ifdef USE_IMGUI
	ImGui::Begin("FieldObject", &showImGuiView);

	/* 種類名など */
	int v = static_cast<int>(type_);

	if (ImGui::DragInt("type_", &v, 0, static_cast<int>(Type::count)-1)) {

		type_ = static_cast<Type>(v);

		UpdateObjectTypeJson();
	}

	// サブ
	int v2 = static_cast<int>(subType_);

	if (ImGui::DragInt("subType_", &v2, 0,0)) {

		subType_ = static_cast<uint32_t>(v2);

		UpdateObjectTypeJson();
	}


	// タイプ名
	ImGui::Text("Type_:    %s", FieldObject::GetFieldObjectTypeName(type_));

	// 種類名
	switch (type_) {
	case Type::kBlock:
		ImGui::Text("subType_: %s", FieldObject::GetFieldObjectTypeName(static_cast<FieldObject::Type>(subType_)));
		break;
	case Type::kGimmick:
		ImGui::Text("subType_: %s", FieldGimmick::GetGimmickTypeName(static_cast<FieldGimmick::GimmickType>(subType_)));
		break;
	case Type::kItem:
		ImGui::Text("subType_: %s", FieldItem::GetItemTypeName(static_cast<FieldItem::ItemType>(subType_)));
		break;
	case Type::kEnemy:
		ImGui::Text("subType_: %s", Enemy::GetEnemyTypeName(static_cast<Enemy::EnemyType>(subType_)));
		break;
	}


	ImGui::Text("UniqueID_: %d", uniqueID_);

	ImGui::Separator();

#endif
}
void FieldObject::EndImGui()
{
#ifdef USE_IMGUI
	ImGui::End();
#endif
}

void FieldObject::UpdateObjectTypeJson()
{

	if (json_ == nullptr) return;
	(*json_)["objectType"] = static_cast<uint32_t>(type_);
	(*json_)["subObjectType"] = subType_;

}



void FieldBlock::Initialize()
{}
void FieldBlock::Update()
{
	FieldObject::Update();
}
void FieldBlock::Draw(Camera& camera)
{
	FieldObject::Draw(camera);
}

void FieldBlock::ImGuiView()
{
#ifdef USE_IMGUI
	FieldObject::BeginImGui();

	ImGui::Text("Block");

	FieldObject::EndImGui();
#endif
}

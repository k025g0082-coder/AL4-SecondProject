#include "FieldObject.h"
#include "FieldGimmick.h"

#include "ImGuiManager.h"

#include "Player.h"
#include "Enemy.h"
#include "FieldItem.h"

#include "Collision.h"


// フィールドの種類名
const char* FieldObject::fieldObjectTypeName[(int)Type::count] = {
	"null",

	"Player",

	"Block",
	"Gimmick",
	"Item",
	"Enemy",

};


//
void FieldObject::Initialize()
{

	// なんかあれば

}
void FieldObject::Update()
{

	GameObject::Update();

}
void FieldObject::Draw()
{

	GameObject::Draw();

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
void FieldBlock::Draw()
{
	FieldObject::Draw();
}

void FieldBlock::ImGuiView()
{
#ifdef USE_IMGUI
	FieldObject::BeginImGui();

	ImGui::Text("Block");

	FieldObject::EndImGui();
#endif
}

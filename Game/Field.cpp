#include "Field.h"
#include "Scene.h"

#include "Editor.h"
#include "HierarchyPanel.h"

#include "GameObject.h"

#include "CameraController.h"

#include "FieldObjectFactory.h"
#include "PostEffectManager.h"

#include "ImGuiManager.h"
#include "UIManager.h"

#include "Collision.h"

std::vector<Bullet> Field::bullets_;

#include <utility>
#include <algorithm>

std::unordered_map<uint32_t, FieldObject*> Field::uniqueIdMap_;

Model* Field::bulletModel_ = nullptr;

/*
	シーンを登録する
*/
REGISTER_SCENE(Field);

void Field::Init()
{
	camera_.Initialize();

	// カメラセット
	Scene::SetSceneCamera(&camera_);

	/* モデル */
	playerModel_ = Model::CreateOBJ("resources/Models/cube/redCube.obj");

	// 赤
	playerModel_->ModelColor({ 1.0f,0,0,1.0f });


	/* 弾 */
	bulletModel_ = Model::CreateOBJ("resources/Models/cube/cube.obj");


	// カメラコントローラー初期化
	CameraController::GetInstance()->Initialize();



	// factoryら 初期化
	EnemyFactory::Initialize();
	FieldObjectFactory::Initialize();
	FieldGimmickFactory::Initialize();
	FieldItemFactory::Initialize();

	/* 増やした / 消されたときのラムダ関数を登録しておく */
	CreateFunctionRegion();
	DeleteFunctionRegion();

	/*
		使う（ヒエラルキーを取得する）レイヤーを宣言
	*/
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("stage");

	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("enemy");

	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("block");
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("gimmick");
	Editor::GetInstance()->GetHierarchyPanel().SetUseGameObjectLayer("item");

	// ロード
	FieldLoad();



}

void Field::Update(Input * input)
{
	input;
	
	if (player_) {

		// カメラ
		//Vector3 targetPosition = player_->GetWorldTransform().translation_;
		//Vector3 targetRotation = player_->GetWorldTransform().rotation_;

		

		//// プレイヤーに追跡
		//camera_.GetWorldTransform().translation_ = targetPosition + targetOffsetPos;
		//camera_.GetWorldTransform().rotation_ = targetRotation + targetOffsetRot;

		/* 
			プレイヤー更新
		*/
		player_->Update();
	}


	// アプデ
	CameraController::GetInstance()->Update();

	/*
		カメラは、カメラコントローラーからコピー
	*/
	if (!Editor::IsEditorMode())
		camera_.SetCamera(CameraController::GetInstance()->GetCamera());
	

	/* 
		敵 更新
	*/
	for (const std::unique_ptr<Enemy>& enemy : enemys_) {
		enemy->Update();
	}


	/* ブロック - 更新 */
	for (const std::unique_ptr<FieldObject>& obj : blocks_) {
		obj->Update();
	}

	/* ギミック - 更新 */
	for (const std::unique_ptr<FieldGimmick>& gmk : gimmicks_) {

		gmk->Update();

		// プレイヤーとギミック判定
		if (player_)
			FieldObject::Collision(player_.get(), gmk.get());
	}

	/* アイテム - 更新 */
	for (const std::unique_ptr<FieldItem>& obj : items_) {

		obj->Update();

		// プレイヤーと当たり判定判定
		if (player_)
			FieldObject::Collision(player_.get(), obj.get());
	}

	/* 
		弾 - 更新
	*/
	for (Bullet& bullet : bullets_) {

		bullet.Update();

		// 敵、プレイヤ等　AABB接触判定
		ToCollisionAllCharactor(bullet);
	}


	// もしdeleteフラグがtrueなら削除
	std::erase_if(
		enemys_, [](std::unique_ptr<Enemy>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		blocks_, [](std::unique_ptr<FieldObject>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		gimmicks_, [](std::unique_ptr<FieldGimmick>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		items_, [](std::unique_ptr<FieldItem>& obj) {
			return obj.get()->IsDelete();
		}
	);
	std::erase_if(
		bullets_, [](Bullet& b) {
			return b.IsDelete();
		}
	);


#ifdef USE_IMGUI
	ImGui::Begin("FieldExample");

	if (player_)
		player_->ImGuiView();



	/*
		てすとUI あにめ
	*/
	if (ImGui::Button("アニメ")) {

		UIManager::PlayAnimationElement(
			"Canvas",
			"element_1",
			"NewAnimetest"
		);
	};


	if (ImGui::Button("Reload")) {

		blocks_.clear();
		gimmicks_.clear();

		FieldLoad();

	}

	ImGui::End();
#endif

}

void Field::Draw()
{
	
	// 描画 
	if (player_)
		player_->Draw();


	for (const std::unique_ptr<Enemy>& enemy : enemys_) {
		enemy->Draw();
	}
	for (Bullet& bullet : bullets_) {
		bullet.Draw();
	}

	for (const std::unique_ptr<FieldObject>& obj : blocks_) {
		obj->Draw();
	}

	for (const std::unique_ptr<FieldGimmick>& gmk : gimmicks_) {
		gmk->Draw();
	}

	for (const std::unique_ptr<FieldItem>& itm : items_) {
		itm->Draw();
	}


}
void Field::FieldLoad() {

	/* 
	
		宣言したレイヤー名のリスト内に配置されたオブジェクト全て読込
		
	*/

	for (const std::string& s : *Editor::GetAlignHierarchyLayerNames()) {
		FieldLayerLoad(s);
	}

}



void Field::FieldLayerLoad(std::string layerName)
{

	// Editorからレイヤーでしわけられた（名前で指定）ヒエラルキーリストをもらう
	auto& hierarchys = Editor::GetHierarchyModelLayer(layerName);

	// レイヤーなかったら
	if (hierarchys.empty()) return;

	/* エディター側ー＞ゲーム側に　データを受け渡す！！！！ */
	for (HierarchyNode*h : hierarchys) {

		if (h->type_ != HierarchyType::kModel) return;

		auto model = dynamic_cast<ModelNode*>(h);

		/* ヒエラルキーから,転送用データに変換する */
		GameObjectData data_ = GameObject::ConvertGameData(*model);

	
		uint32_t value;

		uint32_t defaultType = static_cast<uint32_t>(FieldObject::Type::kBlock);

		/* ファクトリーに登録された、クラス生成の型である識別idを、ヒエラルキーJSONから取得 */
		if (!model->json_.contains("objectType")) {
			
			/*** 無い場合デフォルトでブロック ***/
			value = defaultType;

			model->json_["objectType"] = defaultType;
	
		}
		else {

			// タイプ名取得
			value = model->json_["objectType"].get<uint32_t>();

			// nullなら（しつこい）
			if (value == (int)FieldObject::Type::Null)
				value = defaultType;
		}

		// タイプを記録しとく
		data_.objectID = value;

		value = 0;

		// ==読込２
		if (!model->json_.contains("subObjectType")) {

			// なければ０番
			model->json_["subObjectType"] = 0;

		}
		else {
			// タイプ名取得
			value = model->json_["subObjectType"].get<uint32_t>();
		}

		// サブタイプを記録しとく
		data_.subObjectID = value;


		/* 生成！！！！ */
		CreateGameObject(data_.objectID,data_.subObjectID, *model);

		
	}

}

/*                            */
/*   ゲームオブジェクト生成   */
/*                            */

void Field::CreateGameObject(const uint32_t& type, const uint32_t& subType, ModelNode& hierarchy)
{
	//
	if (type == (uint32_t)FieldObject::Type::Null)
		return;


	/* ヒエラルキーから,転送用データに変換する */
	GameObjectData data_ =
		GameObject::ConvertGameData(hierarchy);

	/* クローンを生成 */
	data_.model = data_.model->Clone();


	data_.objectID = type;
	data_.subObjectID = subType;

	//
	// シーン側に,それぞれのタイプに登録された、SubIDで振り分けられたラムダ式をまとめて実行して生成！！！	
	//

	// キー
	FieldObject::Type type_ = static_cast<FieldObject::Type>(type);

	FieldObject* object = nullptr;

	switch (type_) {

	//
	//  * プレイヤー *
	//
	case FieldObject::Type::kPlayer:

		/* もうすでにいる場合 */
		if (player_ != nullptr) {
			player_.release();
		}

		player_ = std::make_unique<Player>(playerModel_, &camera_, data_, &hierarchy.json_);
		player_->Initialize();


		// Followするターゲット登録
		CameraController::GetInstance()->SetTarget(player_.get());

		CameraController::GetInstance()->SetFollowTargetOffset(
			Vector3{ 0.038f,6.141f,-9.066f },
			Vector3{ 0.580f,-0.042f,-0.000f }
		);

		/* bloomテスト */
		///PostEffectManager::GetInstance()->AddBloomModel(playerModel_, &player_->GetWorldTransform());

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = player_.get();
		object = player_.get();

		break;

	//
	//    ブロック
	//
	case FieldObject::Type::kBlock:

		blocks_.push_back(
			std::move(
				FieldObjectFactory::Create(
					static_cast<FieldObject::BlockType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = blocks_.back().get();
		object = blocks_.back().get();

		break;

	//
	//    ギミック
	//
	case FieldObject::Type::kGimmick:

		gimmicks_.push_back(
			std::move(
				FieldGimmickFactory::Create(
					static_cast<FieldGimmick::GimmickType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = gimmicks_.back().get();
		object = gimmicks_.back().get();

		break;

	//
	//    アイテム
	//
	case FieldObject::Type::kItem:

		items_.push_back(
			std::move(
				FieldItemFactory::Create(
					static_cast<FieldItem::ItemType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = items_.back().get();
		object = items_.back().get();

		break;

	//
	//    敵
	//
	case FieldObject::Type::kEnemy:

		enemys_.push_back(
			std::move(
				EnemyFactory::Create(
					static_cast<Enemy::EnemyType>(data_.subObjectID), data_, &hierarchy.json_)));

		// ヒエラルキ側にも登録
		hierarchy.gameObject_ = enemys_.back().get();
		object = enemys_.back().get();

		break;
	}

	// 例えばFieldObjectTypeが１１とかだったりしたらnullなので・・
	if (object) {
		//
		object->Initialize();
	
		// 各FieldObjectの、uniqueIDを記録
		RecordUniqueId(object);

	}
}


void Field::CreateFunctionRegion()
{
	//
	//     エディタ側で実行される、生成関数の登録
	//
	
	auto& createFunc = Editor::GetInstance()->GetHierarchyPanel().gameObjectAdd_;

	//
	createFunc = [this](const uint32_t& type, const uint32_t& subType,ModelNode& hierarchy) {

		CreateGameObject(type,subType, hierarchy);

	};

}
void Field::DeleteFunctionRegion()
{
	//
	//     エディタ側で実行される、削除関数の登録
	//

	auto& deleteFunc = Editor::GetInstance()->GetHierarchyPanel().gameObjectDelete_;

	//
	deleteFunc = [this](ModelNode& hierarchy) {

		// テンプレート削除関数をつかって検索
		if (DeleteObject(blocks_, hierarchy))return;
		if (DeleteObject(gimmicks_, hierarchy))return;

	};

}

void Field::AddBullet(Bullet::OwnerType type, Vector3 position, Vector3 velocity)
{
	auto& bullet = bullets_.emplace_back();

	// 初期化
	bullet.Initialize(bulletModel_,type,position,velocity);

}

void Field::RecordUniqueId(FieldObject* object)
{
	// UniqueIDを取り出して記録
	uniqueIdMap_[object->GetUniqueID()] = object;

}


void Field::ToCollisionAllCharactor(Bullet& bullet)
{
	// プレイヤー
	if (IsCollision(player_->GetAABB(), bullet.GetAABB())) {

		player_->CollisionBullet();
		bullet.CollisionCharactor();

	}

	// 全敵
	for (const std::unique_ptr<Enemy>& enemy : enemys_) {

		if (IsCollision(enemy->GetAABB(), bullet.GetAABB())) {
			enemy->CollisionBullet();
			bullet.CollisionCharactor();
		}
	}
}

//
//std::unique_ptr<GameObject> FieldExample::ConvertHierarchyToGameObject(std::string hierarchyLayerName,Hierarchy<Model> hierarchy)
//{
//	/* ヒエラルキーのレイヤー名と、一致しなかったら */
//	if (hierarchy.name_ != hierarchyLayerName) 
//		return nullptr;
//
//
//	// キャスト
//	auto* world = dynamic_cast<WorldTransform*>(hierarchy.transform_.get());
//
//	GameObjectData data_;
//
//	/* ヒエラルキーから情報取り出す */
//	data_.position = world->translation_;
//	data_.rotation = world->rotation_;
//	data_.scale = world->scale_;
//
//	//
//	/* モデルそのまんま渡してるから、多分いつかCloneとかするかな..でも個別に色変えたい場合とかはだけどポインタだから全部変わる・・うーｎ */
//	//
//
//	std::unique_ptr<GameObject> result;
//
//
//}
//

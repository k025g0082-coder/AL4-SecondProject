#include "Enemy.h"

// ギミックの種類名
const char* Enemy::EnemyTypeName[(int)EnemyType::count] = {
	"RedEnemy"
};

/*
	赤い敵
*/
void RedEnemy::Initialize()
{
	// 赤い敵　初期化
}

void RedEnemy::Update()
{
	FieldObject::Update();
}

void RedEnemy::Draw()
{
	FieldObject::Draw();
}
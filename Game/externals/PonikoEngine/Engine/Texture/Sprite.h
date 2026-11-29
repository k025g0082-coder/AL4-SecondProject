#pragma once

#include "Vector.h"

#include "ScreenTransform.h"
#include <d3d12.h>

#include <string>
#include <memory>

class Texture;

// テクスチャの頂点データ。要はVS.hlslに送るレイアウト
struct SpriteVertexData {
	Vector4 position;
	Vector2 texcoord;
};

class Sprite {
public:
	Sprite();
	~Sprite();

	void Initialize(std::string texturePath);

	// Assetsからポインタ貰う用
	void Initialize(Texture* texture);


	void TextTextureInitialize(unsigned char* image, int width, int height);

	void TextTextureUpdate(unsigned char* image);

	void Draw();
	void DrawShadowTexture();
	void Draw(ScreenTransform& screenTransform);

	void SetPos(Vector3 pos) {
		
		screenTransform_.translation_ = pos;

		// 更新
		screenTransform_.UpdateMatrix();
	}


	void SetPosition(Vector2 pos) {
		screenTransform_.translation_.x = pos.x;
		screenTransform_.translation_.y = pos.y;

		// 更新
		screenTransform_.UpdateMatrix();
	}

	void SetRotation(float r) {
		screenTransform_.rotation_.z = r;
	}


	enum class anchor{
		leftTop, // 左上
		Center   // 中心
	};

	anchor spriteAnchor = anchor::leftTop;

	// アンカーセット
	void SetAnchor(anchor a) { 

		spriteAnchor = a; 

		// 再設定
		SetSize(imageWidth, imageHeight);
	}

	// サイズ変更
	void SetSize(int width, int height);


	// スプライトの描画Rectを指定
	void SetTextureRect(
		float left,
		float top,
		float width,
		float height);

	int GetImageWidth() { return imageWidth; }
	int GetImageHeight() { return imageHeight; }


	void SetColorRGBA(const Vector4& col) {
		*materialData = col;
	}

	/// <summary>
	/// テクスチャ変更
	/// </summary>
	/// <param name="texture"></param>
	void SetTexture(Texture* texture) {
		texture_ = texture;
	}

	void SetScreenTransform(ScreenTransform screenTransform) { screenTransform_ = screenTransform; }
	ScreenTransform& GetScreenTransform() { return screenTransform_; }
	
	// 行列更新
	void UpdateScreenTransform() {
		screenTransform_.UpdateMatrix();
	}

	// よみこめたか（多分あってない）
	bool IsLoaded();

	// てくうちゃSRV

private:

	int imageWidth = 0;
	int imageHeight = 0;

	// ScreenTransform,扱いやすくメンバ変数のほう
	ScreenTransform screenTransform_;

	// テクスチャManagerから受け取ったTexutre管理番号
	uint32_t textureIndex_ = 0;


	// 外部からテキスチャを貰う場合 またはテキスト用のテキスチャ
	Texture* texture_ = nullptr;


	// テキスト用
	std::unique_ptr<Texture> textTexture_;


	ID3D12Device* device_;

	// 頂点バッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};

	// 0201 マテリアル用のリソース
	ID3D12Resource* materialResource = nullptr;

	ID3D12Resource* vertexResource = nullptr;
	SpriteVertexData* vertexDataSprite = nullptr;

	Vector4* materialData = nullptr;
};


#pragma once

#include "wrl.h"

using namespace Microsoft::WRL;

#include <ft2build.h>
#include FT_FREETYPE_H

#include <string>

#include "Vector.h"

#include <memory>
#include <string>
#include <map>

/*
	Text用　フォント管理
*/

struct FontData {
	FT_Face face = nullptr;
	FT_GlyphSlot slot = nullptr;  // グリフへのショートカット
};

// フォント一個分の設定
struct FontProperty {
	std::string fontName_;		// フォント名
	std::string fontFilePath_;	// フォントのパス
	int fontWidth_  = 0;
	int fontHeight_ = 0;
};
void to_json(nlohmann::json& j, const FontProperty& v);
void from_json(const nlohmann::json& j,  FontProperty& v);





class FontManager
{
public:
	// ｼﾝｸﾞﾙﾄﾝ
	static FontManager* GetInstance();

	void Initialize();

	// 更新
	void Update();


	// 新しいフォント追加されたときの
	void NewFontPopWindow();

	/// <summary>
	/// 新規フォント登録
	/// </summary>
	/// <param name="fontName">フォント名</param>
	/// <param name="font_file_name">フォントPath</param>
	/// <param name="char_width">一文字の横幅</param>
	/// <param name="char_height">一文字の縦幅</param>
	bool RegisterFont(std::string fontName, const char* font_file_name, int char_width, int char_height, bool addProperty = true);

	/// <summary>
	/// フォントデータ取得
	/// </summary>
	/// <param name="fontName">フォント名</param>
	/// <returns></returns>
	FontData* GetFontData(std::string fontName);

	//
	void Save();


	// 登録されているフォント一覧
	std::vector<FontProperty>& GetFontList() { return fontProperties_; };

	const std::vector<std::string>& GetFontNames() const { return fontNames; };

private:

	FT_Library library;   /* handle to library     */

	// フォント名ー＞フォントの生データのマップ
	std::map<std::string, FontData> fonts;
	std::vector<std::string> fontNames; // Combo表示用

	// 投下されたフォントパス
	std::string dropFontPath_;


	// フォントデータ
	std::vector<FontProperty> fontProperties_;
	
	//
	bool isShowNewFontWindow_ = false;
};


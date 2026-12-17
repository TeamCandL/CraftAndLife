#pragma once
#include <Game/Game.h>
#include "ItemId.h"
#include "Player/PlayerJobType.h"
#include "PlayerRoleType.h"

/// @brief アイテムの種類
enum ItemType
{
	Weapons = 0,        ///<	武器
	Tools,              ///<	道具
	WeaponBow,          ///<	弓
	Shield,             ///<	盾
	Arrow,              ///<	矢
	Consumables,        ///<	消費アイテム
	Materials,          ///<	素材アイテム
	Medicals,           ///<	蘇生アイテム
	Backpack,           ///<	バックパック
	EnemyAttack,        ///<	敵の攻撃アイテム
	PlayerAttackSword,  ///<	プレイヤーの剣攻撃アイテム
	PlayerAttackArrow,  ///<	プレイヤーの弓攻撃アイテム
	PlayerAttackTool,   ///<	プレイヤーの採取ツール攻撃アイテム
	ItemTypeMax,        ///<	その他アイテム
};

/// @brief アイテムのクラフトに必要な情報
struct CraftInfo
{
	ItemId _id{};      ///<	クラフトに必要なアイテムID
	int32_t _value{};  ///<	クラフトに必要なアイテムの個数
};
/// @brief インベントリ向けアイテムの情報
struct ItemInfo
{
	ItemId _id{};                  ///<	アイテムID
	ItemType _type{};              ///< アイテムの種類
	std::string _name{};           ///< アイテム名
	Resource<Texture> _imageId{};  ///<	アイテムアイコン画像ID

	bool _isCraftable{};                  ///<	クラフト可能か
	std::vector<CraftInfo> _craftInfo{};  ///<	クラフトに必要なアイテムの情報

	float _coolTime{};           ///< 攻撃判定の持続時間
	int32_t _damageForEnemy{};   ///<	敵への攻撃力
	int32_t _damageForObject{};  ///<	オブジェクトへの攻撃力
	int32_t _damageForMob{};     ///< モブへの攻撃力

	PlayerJobType canUseJobType{};  ///< 使用可能な職業タイプ

	Vec3 colliderSize{};             ///< コライダーの大きさ
	int32_t _craftOutputCount{ 1 };  ///< 1回のクラフトで生成されるアイテムの個数
};

/// @brief アイテムの全情報
struct ItemAllInfo
{
	const ItemId _id{};                  ///<	アイテムID
	const ItemType _type{};              ///<	アイテムの種類
	const std::string _name{};           ///<	アイテム名
	const Resource<Texture> _imageId{};  ///<	アイテム画像ID
	const Resource<Model> _model{};      ///<	アイテムモデル

	const bool _isCraftable{};                  ///<	クラフト可能か
	const std::vector<CraftInfo> _craftInfo{};  ///<	クラフトに必要なアイテムの情報

	const float _damageLifeTime{};     ///<	攻撃判定の持続時間
	const int32_t _damageForEnemy{};   ///<	敵への攻撃力
	const int32_t _damageForObject{};  ///<	オブジェクトへの攻撃力
	const int32_t _damageForMob{};     ///<	モブへの攻撃力

	PlayerJobType canUseJobType{ PlayerJobType_Max };  ///<	使用可能な職業タイプ

	Vec3 colliderSize{};                   ///< コライダーの大きさ
	const int32_t _craftOutputCount{ 1 };  ///< 1回のクラフトで生成されるアイテムの個数
};

/// @brief アイテムのスタック(アイテムのIdと個数)
struct ItemStack
{
	ItemId id{ EMPTY_ITEM_ID };
	int count{ 0 };

	/// @brief 空か否か
	/// @return 空ならtrue
	bool IsEmpty() const
	{
		return count <= 0 || id == EMPTY_ITEM_ID;
	}
	static ItemStack EmptyStack()
	{
		return ItemStack{};
	}
};

bool JobCanCraftOrAddItem(const ItemType _type, PlayerJobType _job);

/// @brief アイテムシステムのデータ
struct ItemSystemData
{
	ItemSystemData();
	/// @brief すべてのアイテムの全情報を格納する
	std::vector<ItemAllInfo> allItemList{};
};

/// @brief アイテム管理のシステム
struct ItemSystem : SystemObjectBase<ItemSystem, ItemSystemData>
{
	/// @brief ItemInfo格納用の情報を取得する
	/// @param id_ 情報を取得したいアイテムのID
	/// @return
	ItemInfo GetInfo(const ItemId id);

	/// @brief
	/// @param _id
	/// @return
	Resource<Model> GetModel(const ItemId _id);

	/// @brief 攻撃用アイテムIdをプレイヤーが取得可能なアイテムIdへ変換する
	/// @param _attackItemId 攻撃用ItemId
	/// @return アタック用アイテムId
	ItemId ConvertAttackItemToCollectibleItem(const ItemId _attackItemId);
};

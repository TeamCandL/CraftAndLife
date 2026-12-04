#include "MiniMap.h"
#include "MiniMapIconDir.h"
#include "MiniMapIconEnemy.h"
#include "MiniMapIconOtherPlayer.h"
#include "IMiniMapIcon.h"

void MiniMap::Start()
{
	for (MiniMapDirection direction{}; direction < MiniMapDirection_Max; direction++)
	{
		objIcons.push_back(GetScene().Instantiate<MiniMapIconDir>(direction));
	}
	GetScene().Instantiate<MiniMapIconOtherPlayer>();
	GetScene().Instantiate<MiniMapIconEnemy>();
}

void MiniMap::Update()
{
	index = 0;
	for (; index < MiniMapDirection_Max; index++)
	{
		Get<IMiniMapIcon>(objIcons[index]);
	}
}

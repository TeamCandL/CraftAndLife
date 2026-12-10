#include "pch\pch.h"
#include "TitleBGM.h"
#include <Base/Manager/AudioManager.h>

void TitleBGM::Start()
{
	Get<AudioManager>().SetBGM(Data().titleBGM);
}
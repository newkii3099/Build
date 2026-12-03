#pragma once

#define MAX_SETTINGS_STRING	0x7F
inline constexpr char DEFAULT_SERVER_HOST[] = "gta-irz.com";

struct stSettings
{
	// client
	char szNickName[24+1];
	char szHost[MAX_SETTINGS_STRING+1];
	int iPort;
	char szPassword[MAX_SETTINGS_STRING+1];
    char szVersion[MAX_SETTINGS_STRING+1];

	// debug
	bool bDebug;
	bool bOnline;
	bool bAutoAim;

	// gui
	char szFont[40];
	float fFontSize;
	int iFontOutline;
	float fChatPosX;
	float fChatPosY;
	float fChatSizeX;
	float fChatSizeY;
	int iChatMaxMessages;
	float fSpawnScreenPosX;
	float fSpawnScreenPosY;
	float fSpawnScreenSizeX;
	float fSpawnScreenSizeY;
	float fHealthBarWidth;
	float fHealthBarHeight;
	float fScoreBoardSizeX;
	float fScoreBoardSizeY;
	bool bPassengerUseTexture;
	float fPassengerTextureSize;
	float fPassengerTextureX;
	float fPassengerTextureY;
	bool bVoiceChatEnable;
	int iVoiceChatKey;
	float fVoiceChatSize;
	float fVoiceChatPosX;
	float fVoiceChatPosY;

	bool iAndroidKeyboard;
	bool iCutout;
	bool iFPSCounter;
	bool iHPArmourText;
	bool iOutfitGuns;
	bool iPCMoney;
	bool iRadarRect;
	bool iSkyBox;
	bool iSnow;
	bool iFirstPerson;

	int iFPSCount;
	float fDrawDistance;
	float fCustomFOV;
	int iSFXVolume;
	int iMusicVolume;
	bool bEnableParticles;
	bool bShowMemDebug;

	bool iDialog;
	int iUIVersion;
};

class CSettings
{
public:
	CSettings();
	~CSettings();

	stSettings& Get() { return m_Settings; }

    const stSettings& GetReadOnly();
    stSettings& GetWrite();
	bool Save();
	void ResetVisualGameplayDefaults();
	
private:
	struct stSettings m_Settings;
};

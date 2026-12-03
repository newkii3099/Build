#include "samp/main.h"
#include "samp/Settings/Settings.h"
#include "vendor/ini/INIReader.h"

#include "vendor/ini/SimpleIni.h"
#include "samp/Multiplayer/Multiplayer.h"

extern CGame *pGame;

CSettings::CSettings()
{
	FLog("Loading settings..");	

	std::string settingsPath = BuildStoragePath("SAMP/settings.ini");
	const char* buff = settingsPath.c_str();

	INIReader reader(buff);

	if(reader.ParseError() < 0)
	{
		FLog("Warning: can't load %s, using defaults", buff);
	}

	// client
	size_t length = 0;
	char fallbackName[0x7F];
	sprintf(fallbackName, "CRYZEN_%d", rand() % 1000);
	length = reader.Get("client", "name", fallbackName).copy(m_Settings.szNickName, 24);
	m_Settings.szNickName[length] = '\0';
	length = reader.Get("client", "host", DEFAULT_SERVER_HOST).copy(m_Settings.szHost, MAX_SETTINGS_STRING);
	m_Settings.szHost[length] = '\0';
	m_Settings.iPort = reader.GetInteger("client", "port", 7777);
	length = reader.Get("client", "password", "").copy(m_Settings.szPassword, MAX_SETTINGS_STRING);
	m_Settings.szPassword[length] = '\0';
    length = reader.Get("client", "version", "0.3.7").copy(m_Settings.szVersion, MAX_SETTINGS_STRING);
    m_Settings.szVersion[length] = '\0';
    m_Settings.bAutoAim = reader.GetBoolean("client", "autoaim", false);

	// debug
	m_Settings.bDebug = reader.GetBoolean("debug", "debug", false);
	m_Settings.bOnline = reader.GetBoolean("debug", "online", true);

	// gui
	length = reader.Get("gui", "Font", "arial.ttf").copy(m_Settings.szFont, MAX_SETTINGS_STRING);
	m_Settings.szFont[length] = '\0';
	m_Settings.fFontSize = reader.GetReal("gui", "FontSize", 30.0f);
	m_Settings.iFontOutline = reader.GetInteger("gui", "FontOutline", 2);

	// chat
	m_Settings.fChatPosX = reader.GetReal("gui", "ChatPosX", 325.0f);
	m_Settings.fChatPosY = reader.GetReal("gui", "ChatPosY", 25.0f);
	m_Settings.fChatSizeX = reader.GetReal("gui", "ChatSizeX", 1150.0f);
	m_Settings.fChatSizeY = reader.GetReal("gui", "ChatSizeY", 220.0f);
	m_Settings.iChatMaxMessages = reader.GetInteger("gui", "ChatMaxMessages", 6);

	// spawnscreen
	m_Settings.fSpawnScreenPosX = reader.GetReal("gui", "SpawnScreenPosX", 660.0f);
	m_Settings.fSpawnScreenPosY = reader.GetReal("gui", "SpawnScreenPosY", 950.0f);
	m_Settings.fSpawnScreenSizeX = reader.GetReal("gui", "SpawnScreenSizeX", 600.0f);
	m_Settings.fSpawnScreenSizeY = reader.GetReal("gui", "SpawnScreenSizeY", 100.0f);

	// nametags
	m_Settings.fHealthBarWidth = reader.GetReal("gui", "HealthBarWidth", 100.0f);
	m_Settings.fHealthBarHeight = reader.GetReal("gui", "HealthBarHeight", 10.0f);

	// scoreboard
	m_Settings.fScoreBoardSizeX = reader.GetReal("gui", "ScoreBoardSizeX", 846.0f);
	m_Settings.fScoreBoardSizeY = reader.GetReal("gui", "ScoreBoardSizeY", 614.0f);

	// passenger
	m_Settings.bPassengerUseTexture = reader.GetBoolean("gui", "PassengerUseTexture", true);
	m_Settings.fPassengerTextureSize = reader.GetReal("gui", "PassengerTextureSize", 30.0f);
	m_Settings.fPassengerTextureX = reader.GetReal("gui", "PassengerTexturePosX", 120.0f);
	m_Settings.fPassengerTextureY = reader.GetReal("gui", "PassengerTexturePosY", 430.0f);

	m_Settings.iDialog = reader.GetBoolean("gui", "Dialog", true);
	m_Settings.iUIVersion = 2;

	m_Settings.bVoiceChatEnable = reader.GetBoolean("gui", "VoiceChatEnable", false);
	m_Settings.iVoiceChatKey = reader.GetInteger("gui", "VoiceChatKey", 66);
	m_Settings.fVoiceChatSize = reader.GetReal("gui", "VoiceChatSize", 30.0f);
	m_Settings.fVoiceChatPosX = reader.GetReal("gui", "VoiceChatPosX", 1520.0f);
	m_Settings.fVoiceChatPosY = reader.GetReal("gui", "VoiceChatPosY", 480.0f);

	m_Settings.iAndroidKeyboard = reader.GetBoolean("gui", "androidkeyboard", false);
	m_Settings.iFirstPerson = reader.GetBoolean("gui", "firstperson", true);
	m_Settings.iCutout = reader.GetBoolean("gui", "cutout", false);
	m_Settings.iFPSCounter = reader.GetBoolean("gui", "fps", false);
	m_Settings.iFPSCount = reader.GetInteger("gui", "FPSLimit", 60);
	m_Settings.fDrawDistance = static_cast<float>(reader.GetReal("gui", "DrawDistance", 1250.0));
	m_Settings.fCustomFOV = static_cast<float>(reader.GetReal("gui", "CustomFOV", 70.0));
	m_Settings.iSFXVolume = reader.GetInteger("gui", "SFXVolume", 64);
	m_Settings.iMusicVolume = reader.GetInteger("gui", "MusicVolume", 64);
	m_Settings.bEnableParticles = reader.GetBoolean("gui", "EnableParticles", true);
	m_Settings.bShowMemDebug = reader.GetBoolean("gui", "ShowMemDebug", false);
	m_Settings.iHPArmourText = reader.GetBoolean("gui", "hparmourtext", false);
	m_Settings.iOutfitGuns = reader.GetBoolean("gui", "outfitguns", false);
	m_Settings.iPCMoney = reader.GetBoolean("gui", "pcmoney", false);
	m_Settings.iRadarRect = reader.GetBoolean("gui", "radarrect", false);
	m_Settings.iSkyBox = reader.GetBoolean("gui", "skybox", false);
	m_Settings.iSnow = reader.GetBoolean("gui", "snow", false);
	FLog("Settings loaded.");
}

const stSettings& CSettings::GetReadOnly()
{
    return m_Settings;
}

stSettings& CSettings::GetWrite()
{
    return m_Settings;
}

void CSettings::ResetVisualGameplayDefaults()
{
	m_Settings.iFPSCount = 60;
	m_Settings.iFPSCounter = false;
	m_Settings.fDrawDistance = 1250.0f;
	m_Settings.fCustomFOV = 70.0f;
	m_Settings.iSFXVolume = 64;
	m_Settings.iMusicVolume = 64;
	m_Settings.bEnableParticles = true;
	m_Settings.bShowMemDebug = false;
	m_Settings.iFirstPerson = true;
	m_Settings.iHPArmourText = false;
	m_Settings.iOutfitGuns = false;
	m_Settings.iPCMoney = false;
	m_Settings.iRadarRect = false;
	m_Settings.iSkyBox = false;
	m_Settings.iSnow = false;
	m_Settings.iAndroidKeyboard = false;
	m_Settings.bAutoAim = false;
	m_Settings.bVoiceChatEnable = true;
	m_Settings.fFontSize = 30.0f;
	m_Settings.iChatMaxMessages = 6;
}

bool CSettings::Save()
{
	std::string settingsPath = BuildStoragePath("SAMP/settings.ini");
	CSimpleIniA ini;
	ini.SetUnicode();
	ini.LoadFile(settingsPath.c_str());

	auto setBool = [&](const char* sec, const char* key, bool val) {
		ini.SetValue(sec, key, val ? "true" : "false");
	};

	setBool("client", "autoaim", m_Settings.bAutoAim);

	ini.SetDoubleValue("gui", "FontSize", m_Settings.fFontSize);
	ini.SetLongValue("gui", "ChatMaxMessages", m_Settings.iChatMaxMessages);
	ini.SetLongValue("gui", "fps", m_Settings.iFPSCounter ? 1 : 0);
	ini.SetLongValue("gui", "FPSLimit", m_Settings.iFPSCount);
	ini.SetDoubleValue("gui", "DrawDistance", m_Settings.fDrawDistance);
	ini.SetDoubleValue("gui", "CustomFOV", m_Settings.fCustomFOV);
	ini.SetLongValue("gui", "SFXVolume", m_Settings.iSFXVolume);
	ini.SetLongValue("gui", "MusicVolume", m_Settings.iMusicVolume);

	setBool("gui", "EnableParticles", m_Settings.bEnableParticles);
	setBool("gui", "ShowMemDebug", m_Settings.bShowMemDebug);
	setBool("gui", "VoiceChatEnable", m_Settings.bVoiceChatEnable);
	setBool("gui", "androidkeyboard", m_Settings.iAndroidKeyboard);
	setBool("gui", "firstperson", m_Settings.iFirstPerson);
	setBool("gui", "hparmourtext", m_Settings.iHPArmourText);
	setBool("gui", "outfitguns", m_Settings.iOutfitGuns);
	setBool("gui", "pcmoney", m_Settings.iPCMoney);
	setBool("gui", "radarrect", m_Settings.iRadarRect);
	setBool("gui", "skybox", m_Settings.iSkyBox);
	setBool("gui", "snow", m_Settings.iSnow);

	SI_Error rc = ini.SaveFile(settingsPath.c_str());
	if (rc < 0) {
		FLog("Settings: failed to save %s (err=%d)", settingsPath.c_str(), (int)rc);
		return false;
	}
	FLog("Settings saved to %s", settingsPath.c_str());
	return true;
}

// Copyright® 2015-2023 PICO Technology Co., Ltd. All rights reserved.
// This plugin incorporates portions of the Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.
// Unreal® Engine, Copyright 1998 – 2023, Epic Games, Inc. All rights reserved.

#pragma once
#include "IXRLoadingScreen.h"
#include "TickableObjectRenderThread.h"
#include "PXR_StereoLayer.h"
#include "PXR_HMDTypes.h"
#include "PXR_HMDRuntimeSettings.h"
#include "PXR_GameFrame.h"

struct FPXRSplashLayer
{
	FPXRSplashDesc Desc;
	FPICOLayerPtr Layer;

public:
#pragma region jiangs
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8
	FPXRSplashLayer(const FPXRSplashDesc& InSplashDesc) : Desc(InSplashDesc), mCallerTexture(InSplashDesc.LoadingTextureFromPath) {}
	FPXRSplashLayer(const FPXRSplashLayer& InSplashLayer) = default;
	TStrongObjectPtr<UTexture> mCallerTexture; // Retain a registered dynamic texture until ClearSplashes.
	TStrongObjectPtr<UTexture> mLoadedTexture; // Retain a texture loaded from the configured path.
#else
	FPXRSplashLayer(const FPXRSplashDesc& InSplashDesc) : Desc(InSplashDesc) {}
	FPXRSplashLayer(const FPXRSplashLayer& InSplashLayer) : Desc(InSplashLayer.Desc), Layer(InSplashLayer.Layer) {}
#endif
#pragma endregion
};

class FPXRSplash : public IXRLoadingScreen, public TSharedFromThis<FPXRSplash>
{
protected:
	class FSplashTicker_RenderThread : public FTickableObjectRenderThread, public TSharedFromThis<FSplashTicker_RenderThread>
	{
	public:
		FSplashTicker_RenderThread(FPXRSplash* InSplash) : FTickableObjectRenderThread(false, true), PXRSplash(InSplash) {}

#pragma region jiangs
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8
		virtual void Tick(FRHICommandListImmediate& RHICmdList, float DeltaTime) override
#else
		virtual void Tick(float DeltaTime) override
#endif
		{
			PXRSplash->SplashTick_RenderThread(DeltaTime);
		}
#pragma endregion
		virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(FPXRSplash, STATGROUP_Tickables); }
		virtual bool IsTickable() const override { return true; }

	protected:
		FPXRSplash* PXRSplash;
	};

public:
	FPXRSplash(FPICOXRHMD* InPICOXRHMD);
	virtual ~FPXRSplash();
	virtual void ShowLoadingScreen() override;
	virtual void HideLoadingScreen() override;
	virtual bool IsPlayingLoadingMovie() const override;
	virtual void ClearSplashes() override;
	virtual void AddSplash(const FSplashDesc& InSplashDesc) override;
	virtual bool IsShown() const override { return bIsShown; }

	void InitSplash();
	void ShutDownSplash();
	void ReleaseResources_RHIThread();

	void OnPreLoadMap(const FString& MapName);
	void AutoShow(bool AutoShowSplash);
	void AddPXRSplashLayers(const FPXRSplashDesc& Splash);
	void SwitchActiveSplash_GameThread();
	TArray<FPICOLayerPtr> PXRLayers_RHIThread;
	FPICOLayerPtr BlackLayer;

protected:
	void SplashTick_RenderThread(float DeltaTime);
	void AddSplashFromPXRSettings();
	void OnPostLoadMap(UWorld*);
	void BeginTicker();
	void EndTicker();
	void ToShow();
	void ToHide();
	void ReleaseAllTextures();
	void ReleaseTexture(FPXRSplashLayer& InSplashLayer);
	void LoadTexture(FPXRSplashLayer& InSplashLayer);
	void RenderSplashFrame_RenderThread(FRHICommandListImmediate& RHICmdList);
#pragma region jiangs
	FPICOXRLayerDesc CreateStereoLayerDescFromPXRSplashDesc(FPXRSplashDesc PXRSplashDesc);
#pragma endregion

	TSharedPtr<FSplashTicker_RenderThread> SplashTicker;
	FCriticalSection RenderThreadLock;
	bool bInitialized;
	FPICOXRHMD* PICOXRHMD;
	FPICOXRRenderBridge* CustomRenderBridge;
	FDelegateHandle PostLoadLevelDelegate;
	UPICOXRSettings* PICOSettings;
	FSettingsPtr Settings;
	FPXRGameFramePtr PXRFrame;
	bool bIsShown;
	bool bSplashNeedUpdateActiveState;
	bool bSplashShouldToShow;

	TArray<FPXRSplashLayer> AddedPXRSplashLayers;
	TArray<FPICOLayerPtr> PXRLayers_RenderThread_Entry;
	TArray<FPICOLayerPtr> PXRLayers_RenderThread;

	int32 FramesOutstanding;
};
typedef TSharedPtr<FPXRSplash> FPICOXRSplashPtr;

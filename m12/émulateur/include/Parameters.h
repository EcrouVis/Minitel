#ifndef PARAMETERS_H
#define PARAMETERS_H

#include "license.h"
#include "GlobalState.h"

#include "miniaudio/miniaudio.h"

struct imguiMemoryView{
	int mem_size=0;
	bool show=false;
	bool follow_address=false;
	unsigned char* mem=NULL;
	unsigned int* op=NULL;
};
struct imgui80C32SFRView{
	bool show=false;
	unsigned char* ACC=NULL;
	unsigned char* B=NULL;
	unsigned char* DPH=NULL;
	unsigned char* DPL=NULL;
	unsigned char* IE=NULL;
	unsigned char* IP=NULL;
	unsigned char* P0=NULL;
	unsigned char* P1=NULL;
	unsigned char* P2=NULL;
	unsigned char* P3=NULL;
	unsigned char* PCON=NULL;
	unsigned char* PSW=NULL;
	unsigned char* RCAP2H=NULL;
	unsigned char* RCAP2L=NULL;
	unsigned char* SBUF=NULL;
	unsigned char* SCON=NULL;
	unsigned char* SP=NULL;
	unsigned char* TCON=NULL;
	unsigned char* T2CON=NULL;
	unsigned char* TH0=NULL;
	unsigned char* TH1=NULL;
	unsigned char* TH2=NULL;
	unsigned char* TL0=NULL;
	unsigned char* TL1=NULL;
	unsigned char* TL2=NULL;
	unsigned char* TMOD=NULL;
};
struct imguiTS9347REGView{
	bool show=false;
	unsigned char* STATUS=NULL;
	unsigned char* COMMAND=NULL;
	unsigned char* R1=NULL;
	unsigned char* R2=NULL;
	unsigned char* R3=NULL;
	unsigned char* R4=NULL;
	unsigned char* R5=NULL;
	unsigned char* R6=NULL;
	unsigned char* R7=NULL;
	unsigned char* DOR=NULL;
	unsigned char* ROR=NULL;
	unsigned char* TGS=NULL;
	unsigned char* PAT=NULL;
	unsigned char* MAT=NULL;
};
struct imguiTS7514REGView{
	bool show=false;
	unsigned char* RPROG=NULL;
	unsigned char* RDTMF=NULL;
	unsigned char* RATE=NULL;
	unsigned char* RWLO=NULL;
	unsigned char* RPTF=NULL;
	unsigned char* RPRF=NULL;
	unsigned char* RHDL=NULL;
	unsigned char* RPRX=NULL;
};
struct P_ImGui{
	bool show_menu=true;
	bool idle=true;
	int window_position[2]={200,200};
	int window_size[2]={640,480};
	
};
struct P_Keyboard{
	bool num_lock=false;
};
struct P_CRT{
	bool error_loading_texture=false;
	void* ts9347=NULL;
};
struct P_Other{
	std::atomic_bool* os_rtc=NULL;
};
struct P_IO{
	P_Keyboard keyboard;
	P_CRT crt;
	P_Other other;
};
struct P_Debug{
	imguiMemoryView eram;
	imguiMemoryView iram;
	imguiMemoryView erom;
	imguiMemoryView vram;
	imgui80C32SFRView sfr;
	imguiTS9347REGView vreg;
	imguiTS7514REGView mreg;
};
struct P_Info{
	static constexpr char title[]="Minitel 12 Philips";
	static constexpr char version[]=M12_VERSION;
	static constexpr char programmers[]="Yves Landemarre";
	constexpr static License lib_licenses[]={
		{lib_imgui,license_imgui},
		{lib_glfw,license_glfw},
		{lib_miniaudio,license_miniaudio},
		{lib_cjson,license_cjson},
		{lib_ixwebsocket,license_ixwebsocket},
#ifdef M12_USE_LIBRESSL
		{lib_libressl,license_libressl},
#endif
#ifdef M12_USE_OPENSSL
		{lib_openssl,license_openssl},
#endif
#ifdef M12_USE_MBEDTLS
		{lib_mbedtls,license_mbedtls},
#endif
#if defined(__MINGW64__) || defined(__MINGW32__)
	{lib_mingw64,license_mingw64},
#endif
	};
	License font_licenses[2]={
		{font_proggyclean,license_proggyclean},
		{font_fontawesome,license_fontawesome}
	};
};
struct Parameters{
	GlobalState* p_gState=NULL;
	P_ImGui imgui;
	P_IO io;
	P_Debug debug;
	P_Info info;
};

#endif
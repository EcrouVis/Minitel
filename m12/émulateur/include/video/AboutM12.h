#ifndef ABOUT_M12_H
#define ABOUT_M12_H
#include "imgui.h"
#include "cJSON/cJSON.h"
#include "license.h"
#include "video/UpdateChecker.h"
class AboutM12{
	public:
		void widget(){
			ImGui::BeginChild("Child", ImGui::GetContentRegionAvail(), ImGuiChildFlags_None, ImGuiWindowFlags_None);
			
			ImGui::Text("%s (ver.:%s)",this->title,this->version);
			this->updateChecker.widget();
			ImGui::SeparatorText("Développeurs");
			ImGui::Text("%s",this->programmers);
			ImGui::SeparatorText("Bibliothèques");
			for (License l:this->lib_licenses){
				if (ImGui::TreeNode(l.title)){
					ImGui::TextUnformatted(l.content);
					ImGui::TreePop();
				}
			}
			ImGui::SeparatorText("Polices de caractères");
			for (License l:this->font_licenses){
				if (ImGui::TreeNode(l.title)){
					ImGui::TextUnformatted(l.content);
					ImGui::TreePop();
				}
			}
			
			ImGui::EndChild();
		}
		
		void importConfig(cJSON* config){
			this->updateChecker.importConfig(config);
		}
		void exportConfig(cJSON* config){
			this->updateChecker.exportConfig(config);
		}
		
		static constexpr char title[]="Minitel 12 Philips";
		static constexpr char version[]=M12_VERSION;
		
	private:
		UpdateChecker updateChecker=UpdateChecker();
		static constexpr char programmers[]="Yves Landemarre";
		static constexpr License lib_licenses[]={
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
#endif
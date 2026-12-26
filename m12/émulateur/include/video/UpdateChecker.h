#ifndef UPDATECHECKER_H
#define UPDATECHECKER_H
#include <thread>
#include <atomic>
#include <cstring>

#include "imgui.h"
#include "cJSON/cJSON.h"

#include "desktop/check_update.h"
#include "Parameters.h"
#include "thread_messaging.h"
#include "io/NotificationServer.h"

class UpdateChecker{
	public:
		~UpdateChecker(){
			if (this->thrd.joinable()) this->thrd.join();
		}
		void widget(){
			if (ImGui::TreeNode("Mise à jour")){
				ImGui::Checkbox("Vérifier au démarrage",&(this->checkStartup));
				bool w=this->working.load(std::memory_order_acquire);
				if (w) ImGui::BeginDisabled();
					if (ImGui::Checkbox("Inclure les préversions",&(this->checkPrerelease))){
						this->checked.store(false,std::memory_order_relaxed);
					}
					if(ImGui::Button("Vérifier les mises à jour")){
						this->check();
					}
				if (w) ImGui::EndDisabled();
				if (this->checked.load(std::memory_order_acquire)){
					if (this->update.load(std::memory_order_acquire)){
						ImGui::SameLine();
						ImGui::Text("Une nouvelle version (%i.%i.%i.%i) est disponible!",
							this->major.load(std::memory_order_relaxed),
							this->minor.load(std::memory_order_relaxed),
							this->patch.load(std::memory_order_relaxed),
							this->tweak.load(std::memory_order_relaxed)
						);
					}
					else{
						ImGui::SameLine();
						ImGui::Text("L'émulateur est à jour!");
					}
				}
				ImGui::TextLinkOpenURL("Ouvrir la page des mises à jour",this->releasePage);
				ImGui::TreePop();
			}
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"at startup");
			if (cJSON_IsBool(c_param)) this->checkStartup=cJSON_IsTrue(c_param);
			
			c_param=cJSON_GetObjectItemCaseSensitive(config,"include prerelease");
			if (cJSON_IsBool(c_param)) this->checkPrerelease=cJSON_IsTrue(c_param);
			
			if (this->checkStartup&&!this->checked.load(std::memory_order_acquire)) this->check();
		}
		
		void exportConfig(cJSON* config){
			cJSON_AddBoolToObject(config,"at startup",this->checkStartup);
			cJSON_AddBoolToObject(config,"include prerelease",this->checkPrerelease);
		}
	private:
		std::thread thrd;
		std::atomic_int major=0;
		std::atomic_int minor=0;
		std::atomic_int patch=0;
		std::atomic_int tweak=0;
		std::atomic_bool update=false;
		std::atomic_bool checked=false;
		std::atomic_bool working=false;
		
		bool checkPrerelease=true;
		bool checkStartup=true;
		static constexpr char releasePage[]="https://github.com/EcrouVis/Minitel/releases";
		
		void check(){
			if (this->thrd.joinable()) this->thrd.join();
			this->working.store(true,std::memory_order_relaxed);
			this->thrd=std::thread(UpdateChecker::checkThread,this,this->checkPrerelease);
		}
		
		static void checkThread(UpdateChecker* puc, bool prerelease){
			int mj=0;
			int mn=0;
			int p=0;
			int t=0;
			getLatestVersionNumber(prerelease,&mj,&mn,&p,&t);
			bool u=true;
			if (mj==M12_VERSION_MAJOR){
				if (mn==M12_VERSION_MINOR){
					if (p==M12_VERSION_PATCH){
						if (t<=M12_VERSION_TWEAK) u=false;
					}
					else if (p<M12_VERSION_PATCH) u=false;
				}
				else if (mn<M12_VERSION_MINOR) u=false;
			}
			else if (mj<M12_VERSION_MAJOR) u=false;
			puc->major.store(mj,std::memory_order_relaxed);
			puc->minor.store(mn,std::memory_order_relaxed);
			puc->patch.store(p,std::memory_order_relaxed);
			puc->tweak.store(t,std::memory_order_relaxed);
			puc->update.store(u,std::memory_order_release);
			puc->checked.store(true,std::memory_order_release);
			if (u){
				getNotificationServer()->notify("Une mise à jour est disponible!",ImVec4(0,1,0,1));
			}
			puc->working.store(false,std::memory_order_release);
		}
};
#endif
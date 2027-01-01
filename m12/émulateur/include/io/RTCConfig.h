#ifndef RTC_CONFIG_H
#define RTC_CONFIG_H
#include "cJSON/cJSON.h"
#include "circuit/CPLD.h"
class RTCConfig{
	public:
		void widget(){
			if (this->cpld!=NULL){
				if (ImGui::Checkbox("Utiliser la date de l'ordinateur pour l'horloge temps réel",&(this->osRTC))){
					this->cpld->OS_RTC.store(this->osRTC,std::memory_order_relaxed);
				}
			}
		}
		
		void setCPLD(MBSL_4000FH5_5* ic){
			this->cpld=ic;
			this->cpld->OS_RTC.store(this->osRTC,std::memory_order_relaxed);
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"os rtc");
			if (cJSON_IsBool(c_param)){
				this->osRTC=cJSON_IsTrue(c_param);
				if (this->cpld!=NULL) this->cpld->OS_RTC.store(this->osRTC,std::memory_order_relaxed);
			}
		}
		void exportConfig(cJSON* config){
			cJSON_AddBoolToObject(config,"os rtc",this->osRTC);
		}
	private:
		MBSL_4000FH5_5* cpld=NULL;
		bool osRTC=false;
};
#endif
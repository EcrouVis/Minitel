#ifndef KEYBOARDINDICATOR_H
#define KEYBOARDINDICATOR_H
#include "imgui.h"
#include "cJSON/cJSON.h"
#include <atomic>
#include <cmath>
#include "circuit/Keyboard.h"
#include "FontAwesomeIcon.h"
class KeyboardIndicator{
	public:
		void Init(){
			ImGuiIO& io=ImGui::GetIO();
			ImFontConfig config;
			io.Fonts->AddFontDefaultBitmap(&config);
			config.MergeMode = false;
			config.GlyphMinAdvanceX=13;
			config.GlyphMaxAdvanceX=13;
			config.SizePixels=13;
			this->font=io.Fonts->AddFontFromMemoryCompressedTTF(FontAwesomeIcon_compressed_data,FontAwesomeIcon_compressed_size,0,&config);
		}
		
		void setKeyboard(Keyboard* kb){
			this->p_keyboard=kb;
		}
		
		void window(){
			if (this->p_keyboard==NULL) return;
			if (this->autoHide&&!this->isSignaling()) return;
			
			ImGui::SetNextWindowBgAlpha(0.50f);
			ImVec2 pos=ImGui::GetMainViewport()->Size;
			pos[0]-=10;
			pos[1]=10;
			ImGui::SetNextWindowPos(pos, ImGuiCond_Always, ImVec2(1, 0));
			ImGui::Begin("keyboard leds",NULL,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBringToFrontOnFocus|ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoNav);
			double t=glfwGetTime();
			double n;
			ImGui::PushFont(this->font);
			switch (this->p_keyboard->LED_POWER.load(std::memory_order_acquire)){
				case Keyboard::LED_ON:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0.2,0.2,1));break;
				case Keyboard::LED_OFF:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.2,0.2,0.2,1));break;
				case Keyboard::LED_BLINK_FAST:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4((modf(t*2,&n)<0.5)?1:0.2,0.2,0.2,1));break;
				case Keyboard::LED_BLINK_SLOW:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4((modf(t*0.5,&n)<0.5)?1:0.2,0.2,0.2,1));break;
			}
			ImGui::Text("\uf011");
			ImGui::PopStyleColor();
			ImGui::NewLine();
			switch (this->p_keyboard->LED_SPEAKER.load(std::memory_order_acquire)){
				case Keyboard::LED_ON:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0.2,0.2,1));break;
				case Keyboard::LED_OFF:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(0.2,0.2,0.2,1));break;
				case Keyboard::LED_BLINK_FAST:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4((modf(t*2,&n)<0.5)?1:0.2,0.2,0.2,1));break;
				case Keyboard::LED_BLINK_SLOW:ImGui::PushStyleColor(ImGuiCol_Text,ImVec4((modf(t*0.5,&n)<0.5)?1:0.2,0.2,0.2,1));break;
			}
			ImGui::Text("\uf028");
			ImGui::PopStyleColor();
			ImGui::PopFont();
			ImGui::End();
		}
		
		void widget(){
			if (ImGui::TreeNode("Témoins lumineux")){
				ImGui::Checkbox("Cacher automatiquement les lampes témoins du clavier",&(this->autoHide));
				ImGui::TreePop();
			}
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"auto hide indicator");
			if (cJSON_IsBool(c_param)) this->autoHide=cJSON_IsTrue(c_param);
		}
		
		void exportConfig(cJSON* config){
			cJSON_AddBoolToObject(config,"auto hide indicator",this->autoHide);
		}
	private:
		ImFont* font;
		Keyboard* p_keyboard=NULL;
		bool autoHide=true;
	
		bool isSignaling(){
			return this->p_keyboard->LED_POWER.load(std::memory_order_acquire)!=Keyboard::LED_OFF||this->p_keyboard->LED_SPEAKER.load(std::memory_order_acquire)!=Keyboard::LED_OFF;
		}
};
#endif
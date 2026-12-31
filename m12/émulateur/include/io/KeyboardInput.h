#ifndef KEYBOARDINPUT_H
#define KEYBOARDINPUT_H
#include <atomic>
#include "circuit/Keyboard.h"
#include <algorithm>
#include "cJSON/cJSON.h"
#include "imgui.h"

//translation table: physical key -> M12 key
constexpr unsigned short M12_FLAG_N2_=0x0000;//no key defined
constexpr unsigned short M12_FLAG_S2_=0x0000;
constexpr unsigned short M12_FLAG_C2_=0x0000;
constexpr unsigned short M12_FLAG_A2_=0x0000;
constexpr unsigned short M12_FLAG_SA2_=0x0000;
constexpr unsigned short M12_FLAG_N2S=0x0001;//no mod to shift
constexpr unsigned short M12_FLAG_N2C=0x0002;//no mod to ctrl
constexpr unsigned short M12_FLAG_N2N=0x0003;//no mod to no mod
constexpr unsigned short M12_FLAG_S2S=0x0004;//...
constexpr unsigned short M12_FLAG_S2C=0x0008;
constexpr unsigned short M12_FLAG_S2N=0x000C;//shift to no mod
constexpr unsigned short M12_FLAG_C2S=0x0010;
constexpr unsigned short M12_FLAG_C2C=0x0020;
constexpr unsigned short M12_FLAG_C2N=0x0030;
constexpr unsigned short M12_FLAG_A2S=0x0040;
constexpr unsigned short M12_FLAG_A2C=0x0080;
constexpr unsigned short M12_FLAG_A2N=0x00C0;//altgr to no mod
constexpr unsigned short M12_FLAG_SA2S=0x0100;
constexpr unsigned short M12_FLAG_SA2C=0x0200;
constexpr unsigned short M12_FLAG_SA2N=0x0300;//shift+altgr to no mod
// 1 row: flags / no mods key / shift key / ctrl key / altgr key /shift+altgr key
//in: physical key, shift, ctrl, altgr
//out: M12 key, shift, ctrl

class KeyboardInput{
	public:
		
		static constexpr unsigned char M12_SPECIAL_MENU=0xC1;
		static constexpr unsigned char M12_SPECIAL_SCREENSHOT=0xC3;
		static constexpr unsigned char M12_SPECIAL_FULLSCREEN=0xC5;
		static constexpr unsigned char M12_SPECIAL_TOOGLE_HANDSET=0xC7;
		static constexpr unsigned char M12_SPECIAL_ALT_KEY=0xC9;
		static constexpr unsigned char M12_SPECIAL_TEST=0xCB;
		
		void setTranslationTableAZERTY(){
			constexpr unsigned char M12_FLAG_BASIC=M12_FLAG_N2N|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2_|M12_FLAG_SA2_;
			constexpr unsigned char M12_FLAG_BASIC_A2N=M12_FLAG_N2N|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2N|M12_FLAG_SA2_;
			constexpr unsigned char M12_FLAG_BASIC_A2S=M12_FLAG_N2N|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2S|M12_FLAG_SA2_;
			constexpr unsigned char M12_FLAG_BASIC_A2C=M12_FLAG_N2N|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2C|M12_FLAG_SA2_;
			constexpr unsigned char M12_FLAG_FORCE_SHIFT=M12_FLAG_N2S|M12_FLAG_S2S|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_;
			constexpr unsigned char M12_FLAG_FORCE_NO_SHIFT=M12_FLAG_N2N|M12_FLAG_S2N|M12_FLAG_C2C|M12_FLAG_A2_|M12_FLAG_SA2_;

			constexpr int AZERTY_KEY_SQUARE=96;
			constexpr int AZERTY_KEY_1=49;
			constexpr int AZERTY_KEY_2=50;
			constexpr int AZERTY_KEY_3=51;
			constexpr int AZERTY_KEY_4=52;
			constexpr int AZERTY_KEY_5=53;
			constexpr int AZERTY_KEY_6=54;
			constexpr int AZERTY_KEY_7=55;
			constexpr int AZERTY_KEY_8=56;
			constexpr int AZERTY_KEY_9=57;
			constexpr int AZERTY_KEY_0=48;
			constexpr int AZERTY_KEY_DEGREE=45;
			constexpr int AZERTY_KEY_PLUS=61;

			constexpr int AZERTY_KEY_A=81;
			constexpr int AZERTY_KEY_Z=87;
			constexpr int AZERTY_KEY_E=69;
			constexpr int AZERTY_KEY_R=82;
			constexpr int AZERTY_KEY_T=84;
			constexpr int AZERTY_KEY_Y=89;
			constexpr int AZERTY_KEY_U=85;
			constexpr int AZERTY_KEY_I=73;
			constexpr int AZERTY_KEY_O=79;
			constexpr int AZERTY_KEY_P=80;
			constexpr int AZERTY_KEY_DIAERESIS=91;
			constexpr int AZERTY_KEY_POUND=93;

			constexpr int AZERTY_KEY_Q=65;
			constexpr int AZERTY_KEY_S=83;
			constexpr int AZERTY_KEY_D=68;
			constexpr int AZERTY_KEY_F=70;
			constexpr int AZERTY_KEY_G=71;
			constexpr int AZERTY_KEY_H=72;
			constexpr int AZERTY_KEY_J=74;
			constexpr int AZERTY_KEY_K=75;
			constexpr int AZERTY_KEY_L=76;
			constexpr int AZERTY_KEY_M=59;
			constexpr int AZERTY_KEY_PERCENT=39;
			constexpr int AZERTY_KEY_MU=92;

			constexpr int AZERTY_KEY_GREATER_THAN=162;
			constexpr int AZERTY_KEY_W=90;
			constexpr int AZERTY_KEY_X=88;
			constexpr int AZERTY_KEY_C=67;
			constexpr int AZERTY_KEY_V=86;
			constexpr int AZERTY_KEY_B=66;
			constexpr int AZERTY_KEY_N=78;
			constexpr int AZERTY_KEY_QUESTION=77;
			constexpr int AZERTY_KEY_PERIOD=44;
			constexpr int AZERTY_KEY_SLASH=46;
			constexpr int AZERTY_KEY_SECTION=47;
			
			this->eraseTable();
			this->setKey(GLFW_KEY_F1,M12_FLAG_N2N,this->M12_SPECIAL_MENU,0,0,0,0);//menu
			this->setKey(GLFW_KEY_F10,M12_FLAG_N2N,this->M12_SPECIAL_SCREENSHOT,0,0,0,0);//screenshot
			this->setKey(GLFW_KEY_F11,M12_FLAG_N2N,this->M12_SPECIAL_FULLSCREEN,0,0,0,0);//fullscreen
			this->setKey(GLFW_KEY_RIGHT_ALT,0,this->M12_SPECIAL_ALT_KEY,0,0,0,0);//AltGr
			this->setKey(GLFW_KEY_F12,0,this->M12_SPECIAL_TEST,0,0,0,0);//tests
			
			this->setKey(GLFW_KEY_LEFT_ALT,0,0xA3,0,0,0,0);//Fnct
			this->setKey(GLFW_KEY_LEFT_SHIFT,0,0xAF,0,0,0,0);//Shift
			this->setKey(GLFW_KEY_RIGHT_SHIFT,0,0xAF,0,0,0,0);
			this->setKey(GLFW_KEY_LEFT_CONTROL,0,0x9D,0,0,0,0);//Ctrl
			this->setKey(GLFW_KEY_RIGHT_CONTROL,0,0x9D,0,0,0,0);
			
			this->setKey(AZERTY_KEY_A,M12_FLAG_BASIC_A2N,0xBB,0xBB,0xBB,0x45,0);//A / appel Annuaire
			this->setKey(AZERTY_KEY_Z,M12_FLAG_BASIC_A2N,0xB7,0xB7,0xB7,0x25,0);//Z / appel n°51
			this->setKey(AZERTY_KEY_E,M12_FLAG_BASIC,0xB9,0xB9,0xB9,0,0);//E
			this->setKey(AZERTY_KEY_R,M12_FLAG_BASIC_A2N,0xA9,0xA9,0xA9,0x33,0);//R / appel Répertoire
			this->setKey(AZERTY_KEY_T,M12_FLAG_BASIC_A2N,0x97,0x97,0x97,0x35,0);//T / téléphone
			this->setKey(AZERTY_KEY_Y,M12_FLAG_BASIC,0x87,0x87,0x87,0,0);//Y
			this->setKey(AZERTY_KEY_U,M12_FLAG_BASIC,0x77,0x77,0x77,0,0);//U
			this->setKey(AZERTY_KEY_I,M12_FLAG_BASIC_A2S,0x67,0x67,0x67,0x45,0);//I / Impr.
			this->setKey(AZERTY_KEY_O,M12_FLAG_BASIC,0x69,0x69,0x69,0,0);//O
			this->setKey(AZERTY_KEY_P,M12_FLAG_BASIC_A2N,0x57,0x57,0x57,0x23,0);//P / Volume +
			this->setKey(AZERTY_KEY_Q,M12_FLAG_BASIC,0xBF,0xBF,0xBF,0,0);//Q
			this->setKey(AZERTY_KEY_S,M12_FLAG_BASIC,0xBD,0xBD,0xBD,0,0);//S
			this->setKey(AZERTY_KEY_D,M12_FLAG_BASIC,0xAB,0xAB,0xAB,0,0);//D
			this->setKey(AZERTY_KEY_F,M12_FLAG_BASIC,0x99,0x99,0x99,0,0);//F
			this->setKey(AZERTY_KEY_G,M12_FLAG_BASIC,0x8B,0x8B,0x8B,0,0);//G
			this->setKey(AZERTY_KEY_H,M12_FLAG_BASIC,0x89,0x89,0x89,0,0);//H
			this->setKey(AZERTY_KEY_J,M12_FLAG_BASIC,0x79,0x79,0x79,0,0);//J
			this->setKey(AZERTY_KEY_K,M12_FLAG_BASIC,0x6B,0x6B,0x6B,0,0);//K
			this->setKey(AZERTY_KEY_L,M12_FLAG_BASIC,0x59,0x59,0x59,0,0);//L
			this->setKey(AZERTY_KEY_M,M12_FLAG_BASIC_A2N,0x3B,0x3B,0x3B,0x13,0);//M / Volume -
			this->setKey(AZERTY_KEY_W,M12_FLAG_BASIC,0xAD,0xAD,0xAD,0,0);//W
			this->setKey(AZERTY_KEY_X,M12_FLAG_BASIC,0x9B,0x9B,0x9B,0,0);//X
			this->setKey(AZERTY_KEY_C,M12_FLAG_BASIC_A2N,0x8D,0x8D,0x8D,this->M12_SPECIAL_TOOGLE_HANDSET,0);//C / toogle handset
			this->setKey(AZERTY_KEY_V,M12_FLAG_BASIC,0x8F,0x8F,0x8F,0,0);//V
			this->setKey(AZERTY_KEY_B,M12_FLAG_BASIC_A2N,0x7D,0x7D,0x7D,0x15,0);//B / appel Bis
			this->setKey(AZERTY_KEY_N,M12_FLAG_BASIC,0x7B,0x7B,0x7B,0,0);//N
			this->setKey(GLFW_KEY_SPACE,M12_FLAG_BASIC,0x7F,0x7F,0x7F,0,0);//espace
			this->setKey(GLFW_KEY_ENTER,M12_FLAG_BASIC,0x39,0x39,0x39,0,0);//entrée
			this->setKey(GLFW_KEY_KP_ENTER,M12_FLAG_BASIC,0x39,0x39,0x39,0,0);
			this->setKey(AZERTY_KEY_QUESTION,M12_FLAG_BASIC,0x6F,0x6F,0x6F,0,0);//,
			this->setKey(GLFW_KEY_KP_DECIMAL,M12_FLAG_FORCE_SHIFT,0x6D,0x6D,0,0,0);//;
			this->setKey(AZERTY_KEY_PERIOD,M12_FLAG_BASIC,0x6D,0x6D,0x6D,0,0);
			this->setKey(GLFW_KEY_KP_DIVIDE,M12_FLAG_FORCE_SHIFT,0x3D,0x3D,0,0,0);//:
			this->setKey(AZERTY_KEY_SLASH,M12_FLAG_BASIC,0x3D,0x3D,0x3D,0,0);
			
			this->setKey(GLFW_KEY_KP_0,M12_FLAG_BASIC,0x2F,0x2F,0x2F,0,0);//numpad 0
			this->setKey(GLFW_KEY_KP_1,M12_FLAG_BASIC,0x27,0x27,0x27,0,0);//numpad 1
			this->setKey(GLFW_KEY_KP_2,M12_FLAG_BASIC,0x17,0x17,0x17,0,0);//numpad 2
			this->setKey(GLFW_KEY_KP_3,M12_FLAG_BASIC,0x21,0x21,0x21,0,0);//numpad 3
			this->setKey(GLFW_KEY_KP_4,M12_FLAG_BASIC,0x19,0x19,0x19,0,0);//numpad 4
			this->setKey(GLFW_KEY_KP_5,M12_FLAG_BASIC,0x29,0x29,0x29,0,0);//numpad 5
			this->setKey(GLFW_KEY_KP_6,M12_FLAG_BASIC,0x11,0x11,0x11,0,0);//numpad 6
			this->setKey(GLFW_KEY_KP_7,M12_FLAG_BASIC,0x2B,0x2B,0x2B,0,0);//numpad 7
			this->setKey(GLFW_KEY_KP_8,M12_FLAG_BASIC,0x1B,0x1B,0x1B,0,0);//numpad 8
			this->setKey(GLFW_KEY_KP_9,M12_FLAG_BASIC,0x2D,0x2D,0x2D,0,0);//numpad 9
			
			this->setKey(GLFW_KEY_F2,M12_FLAG_BASIC,0x95,0x95,0x95,0,0);//F2=Sommaire
			this->setKey(GLFW_KEY_F3,M12_FLAG_BASIC,0x93,0x93,0x93,0,0);//F3=Guide
			this->setKey(GLFW_KEY_F4,M12_FLAG_BASIC,0x85,0x85,0x85,0,0);//F4=Annulation
			this->setKey(GLFW_KEY_F5,M12_FLAG_BASIC,0x83,0x83,0x83,0,0);//F5=Correction
			this->setKey(GLFW_KEY_F6,M12_FLAG_BASIC,0x75,0x75,0x75,0,0);//F6=Retour
			this->setKey(GLFW_KEY_F7,M12_FLAG_BASIC,0x73,0x73,0x73,0,0);//F7=Suite
			this->setKey(GLFW_KEY_F8,M12_FLAG_BASIC,0x65,0x65,0x65,0,0);//F8=Répétition
			this->setKey(GLFW_KEY_F9,M12_FLAG_BASIC,0x63,0x63,0x63,0,0);//F9=Envoi
			
			this->setKey(AZERTY_KEY_SQUARE,M12_FLAG_BASIC,0x55,0x55,0x55,0,0);//²=On/Off
			this->setKey(GLFW_KEY_BACKSPACE,M12_FLAG_BASIC,0x31,0x31,0x31,0,0);//Backspace=mem
			this->setKey(GLFW_KEY_TAB,M12_FLAG_BASIC,0xB5,0xB5,0xB5,0,0);//Tab=Connex/Fin
			this->setKey(GLFW_KEY_ESCAPE,M12_FLAG_BASIC,0xA5,0xA5,0xA5,0,0);//Echap=Esc
			this->setKey(GLFW_KEY_CAPS_LOCK,M12_FLAG_BASIC,0x9F,0x9F,0x9F,0,0);//Min/Maj
			
			this->setKey(GLFW_KEY_UP,M12_FLAG_BASIC,0x5B,0x5B,0x5B,0,0);//flèche haut
			this->setKey(GLFW_KEY_LEFT,M12_FLAG_BASIC,0x5D,0x5D,0x5D,0,0);//flèche gauche
			this->setKey(GLFW_KEY_DOWN,M12_FLAG_BASIC,0x5F,0x5F,0x5F,0,0);//flèche bas
			this->setKey(GLFW_KEY_RIGHT,M12_FLAG_BASIC,0x3F,0x3F,0x3F,0,0);//flèche right
			
			this->setKey(AZERTY_KEY_1,M12_FLAG_BASIC,0xB3,0xB3,0xB3,0,0);//&
			this->setKey(AZERTY_KEY_2,M12_FLAG_BASIC_A2C,0xB1,0xB1,0xB1,0x19,0);//é / numpad 4 (ctrl)
			this->setKey(AZERTY_KEY_3,M12_FLAG_BASIC_A2N,0xA7,0xA7,0xA7,0x1D,0);//" / #
			this->setKey(AZERTY_KEY_4,M12_FLAG_BASIC_A2C,0xA1,0xA1,0xA1,0x27,0);//' / numpad 1 (ctrl)
			this->setKey(AZERTY_KEY_5,M12_FLAG_BASIC_A2S,0x91,0x91,0x91,0x1F,0);//( / *
			this->setKey(GLFW_KEY_KP_SUBTRACT,M12_FLAG_FORCE_NO_SHIFT,0x81,0x81,0x81,0,0);//-
			this->setKey(AZERTY_KEY_6,M12_FLAG_BASIC_A2C,0x81,0x81,0x81,0x17,0);//- / numpad 2 (ctrl)
			this->setKey(AZERTY_KEY_7,M12_FLAG_BASIC_A2C,0x71,0x71,0x71,0x29,0);//è / numpad 5 (ctrl)
			this->setKey(AZERTY_KEY_9,M12_FLAG_BASIC_A2S,0x51,0x51,0x51,0x2F,0);//ç / numpad 0 (shift)
			this->setKey(AZERTY_KEY_0,M12_FLAG_BASIC_A2C,0x53,0x53,0x53,0x73,0);//à / Suite (ctrl)
			this->setKey(AZERTY_KEY_DEGREE,M12_FLAG_BASIC_A2S,0x37,0x37,0x37,0x1D,0);//) / #
			
			this->setKey(AZERTY_KEY_8,M12_FLAG_N2S|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2S,0x2D,0x61,0x61,0x21,0);//numpad 9 (shift) / !  / ! / numpad 3 (shift)
			this->setKey(AZERTY_KEY_SECTION,M12_FLAG_BASIC,0x61,0x11,0x61,0,0);// ! / numpad 6 / !
			this->setKey(GLFW_KEY_KP_MULTIPLY,M12_FLAG_FORCE_NO_SHIFT,0x1F,0x1F,0x1F,0,0);//*
			this->setKey(AZERTY_KEY_MU,M12_FLAG_N2N|M12_FLAG_S2_|M12_FLAG_C2C|M12_FLAG_A2_,0x1F,0,0x1F,0,0);
			this->setKey(AZERTY_KEY_DIAERESIS,M12_FLAG_N2C|M12_FLAG_S2C|M12_FLAG_C2C|M12_FLAG_A2_,0x95,0x93,0x95,0,0);//Sommaire (ctrl) / Guide (ctrl) / Sommaire (ctrl)
			this->setKey(AZERTY_KEY_POUND,M12_FLAG_N2S|M12_FLAG_S2C|M12_FLAG_C2S|M12_FLAG_A2_,0x19,0x85,0x19,0,0);//numpad 4 (shift) / Annulation (ctrl) / numpad 4 (shift)
			this->setKey(AZERTY_KEY_PERCENT,M12_FLAG_N2C|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2_,0x83,0x29,0x83,0,0);//Correction (ctrl) / numpad 5 (shift) / Correction (ctrl)
			this->setKey(GLFW_KEY_KP_EQUAL,M12_FLAG_FORCE_SHIFT,0x1B,0x1B,0,0,0);//numpad 8 (shift)
			this->setKey(GLFW_KEY_KP_ADD,M12_FLAG_FORCE_SHIFT,0x2B,0x2B,0,0,0);//numpad 7 (shift)
			this->setKey(AZERTY_KEY_PLUS,M12_FLAG_N2S|M12_FLAG_S2S|M12_FLAG_C2_|M12_FLAG_A2C,0x1B,0x2B,0,0x21,0);//numpad 8 (shift) / numpad 7 (shift) / numpad 3 (ctrl)
			this->setKey(AZERTY_KEY_GREATER_THAN,M12_FLAG_FORCE_SHIFT,0x27,0x17,0,0,0);//numpad 1 (shift) / numpad 2 (shift)
		}
		
		void TranslationTableFromJSON(cJSON* json){
			if (cJSON_IsArray(json)){
				this->eraseTable();
				cJSON* rule;
				cJSON_ArrayForEach(rule,json){
					cJSON* key=cJSON_GetObjectItemCaseSensitive(rule,"Key");
					if (cJSON_IsNumber(key)&&key->valueint>=0&&key->valueint<=GLFW_KEY_LAST){
						cJSON* mod=cJSON_GetObjectItemCaseSensitive(rule,"Mod");
						if (cJSON_IsNumber(mod)){
							cJSON* vkey=cJSON_GetObjectItemCaseSensitive(rule,"VKey");
							if (cJSON_IsArray(vkey)&&cJSON_GetArraySize(vkey)==5){
								cJSON* N=vkey->child;
								cJSON* S=N->next;
								cJSON* C=S->next;
								cJSON* A=C->next;
								cJSON* SA=A->next;
								if (cJSON_IsNumber(N)&&cJSON_IsNumber(S)&&cJSON_IsNumber(C)&&cJSON_IsNumber(A)&&cJSON_IsNumber(SA)&&
									N->valueint>=0&&N->valueint<256&&
									S->valueint>=0&&S->valueint<256&&
									C->valueint>=0&&C->valueint<256&&
									A->valueint>=0&&A->valueint<256&&
									SA->valueint>=0&&SA->valueint<256){
									this->setKey(key->valueint,(unsigned short)mod->valueint,(unsigned char)N->valueint,(unsigned char)S->valueint,(unsigned char)C->valueint,(unsigned char)A->valueint,(unsigned char)SA->valueint);
								}
							}
						}
					}
				}
			}
		}
		
		cJSON* TranslationTableToJSON(){
			cJSON* json=cJSON_CreateArray();
			for (int k: this->tableOrder){
				cJSON* rule=cJSON_CreateObject();
				cJSON* key=cJSON_CreateNumber(k);
				cJSON* mod=cJSON_CreateNumber(this->translationKeyTableM[k]);
				cJSON* vkey=cJSON_CreateArray();
				
				cJSON* N=cJSON_CreateNumber(this->translationKeyTableK[k][0]);
				cJSON* S=cJSON_CreateNumber(this->translationKeyTableK[k][1]);
				cJSON* C=cJSON_CreateNumber(this->translationKeyTableK[k][2]);
				cJSON* A=cJSON_CreateNumber(this->translationKeyTableK[k][3]);
				cJSON* SA=cJSON_CreateNumber(this->translationKeyTableK[k][4]);
				
				cJSON_AddItemToArray(vkey,N);
				cJSON_AddItemToArray(vkey,S);
				cJSON_AddItemToArray(vkey,C);
				cJSON_AddItemToArray(vkey,A);
				cJSON_AddItemToArray(vkey,SA);
				
				cJSON_AddItemToObject(rule,"Key",key);
				cJSON_AddItemToObject(rule,"Mod",mod);
				cJSON_AddItemToObject(rule,"VKey",vkey);
				
				cJSON_AddItemToArray(json,rule);
			}
			return json;
		}
		
		void InputTranslationWidget(){
			ImGui::Text("Les touches de l'émulateur sont les suivantes:");
			int removeKey=0;
			if (ImGui::BeginTable("Touche",6,ImGuiTableFlags_BordersV|ImGuiTableFlags_SizingFixedSame|ImGuiTableFlags_ScrollX|ImGuiTableFlags_ScrollY|ImGuiTableFlags_RowBg|ImGuiTableFlags_HighlightHoveredColumn,ImVec2(0, 0))){
				ImGui::TableSetupScrollFreeze(0, 1);
				ImGui::TableSetupColumn("Touche physique", ImGuiTableColumnFlags_None);
				ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_None);
				ImGui::TableSetupColumn("Action (Shift)", ImGuiTableColumnFlags_None);
				ImGui::TableSetupColumn("Action (Ctrl)", ImGuiTableColumnFlags_None);
				ImGui::TableSetupColumn("Action (AltGr)", ImGuiTableColumnFlags_None);
				ImGui::TableSetupColumn("Action (Shift+AltGr)", ImGuiTableColumnFlags_None);
				ImGui::TableHeadersRow();
				
				for (size_t n=0;n<this->tableOrder.size();n++){
					int i=this->tableOrder[n];
					if (this->translationKeyTableM[i]!=(M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_)){
						ImGui::PushID(n);
						ImGui::TableNextRow();
						ImGui::TableSetColumnIndex(0);
						if (ImGui::Button("×")){
							removeKey=i;
						}
						ImGui::SameLine();
						ImGui::Selectable(this->getKeyName(i,0),false,ImGuiSelectableFlags_SpanAllColumns|ImGuiSelectableFlags_AllowOverlap);
						if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)){
							ImGui::SetDragDropPayload("DND_KEY_INDEX", &n, sizeof(size_t));
							ImGui::Text("Déplacer %s",this->getKeyName(i,0));
							ImGui::EndDragDropSource();
						}
						if (ImGui::BeginDragDropTarget()){
							if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("DND_KEY_INDEX")){
								size_t payload_n = *(const size_t*)payload->Data;
								int v=this->tableOrder[payload_n];
								if (n<payload_n){
									this->tableOrder.erase(this->tableOrder.begin()+payload_n);
									this->tableOrder.insert(this->tableOrder.begin()+n,v);
								}
								else if (n>payload_n){
									this->tableOrder.insert(this->tableOrder.begin()+n+1,v);
									this->tableOrder.erase(this->tableOrder.begin()+payload_n);
								}
							}
							ImGui::EndDragDropTarget();
						}
						if ((this->translationKeyTableM[i]&M12_FLAG_N2N)!=M12_FLAG_N2_){
							ImGui::TableSetColumnIndex(1);
							ImGui::Text("%s",this->getM12KeyName(this->translationKeyTableK[i][0],
																(bool)(this->translationKeyTableM[i]&M12_FLAG_N2S),
																(bool)(this->translationKeyTableM[i]&M12_FLAG_N2C)
							));
						}
						if ((this->translationKeyTableM[i]&M12_FLAG_S2N)!=M12_FLAG_S2_){
							ImGui::TableSetColumnIndex(2);
							ImGui::Text("%s",this->getM12KeyName(this->translationKeyTableK[i][1],
																(bool)(this->translationKeyTableM[i]&M12_FLAG_S2S),
																(bool)(this->translationKeyTableM[i]&M12_FLAG_S2C)
							));
						}
						if ((this->translationKeyTableM[i]&M12_FLAG_C2N)!=M12_FLAG_C2_){
							ImGui::TableSetColumnIndex(3);
							ImGui::Text("%s",this->getM12KeyName(this->translationKeyTableK[i][2],
																(bool)(this->translationKeyTableM[i]&M12_FLAG_C2S),
																(bool)(this->translationKeyTableM[i]&M12_FLAG_C2C)
							));
						}
						if ((this->translationKeyTableM[i]&M12_FLAG_A2N)!=M12_FLAG_A2_){
							ImGui::TableSetColumnIndex(4);
							ImGui::Text("%s",this->getM12KeyName(this->translationKeyTableK[i][3],
																(bool)(this->translationKeyTableM[i]&M12_FLAG_A2S),
																(bool)(this->translationKeyTableM[i]&M12_FLAG_A2C)
							));
						}
						if ((this->translationKeyTableM[i]&M12_FLAG_SA2N)!=M12_FLAG_SA2_){
							ImGui::TableSetColumnIndex(5);
							ImGui::Text("%s",this->getM12KeyName(this->translationKeyTableK[i][4],
																(bool)(this->translationKeyTableM[i]&M12_FLAG_SA2S),
																(bool)(this->translationKeyTableM[i]&M12_FLAG_SA2C)
							));
						}
						ImGui::PopID();
					}
				}
				
				ImGui::TableNextRow();
				if (this->scrollToBottom){
					this->scrollToBottom=false;
					ImGui::SetScrollHereY();
				}
				ImGui::TableSetColumnIndex(0);
				bool couldNotBind=((this->bindedKey==GLFW_KEY_UNKNOWN)?true:(this->translationKeyTableM[this->bindedKey]!=(M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_)))||this->bindKey||(this->bindedVKeyM==(M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_));
				if (couldNotBind) ImGui::BeginDisabled();
					if (ImGui::Button("+##add_key")){
						this->setKey(this->bindedKey,this->bindedVKeyM,this->bindedVKeyK[0],this->bindedVKeyK[1],this->bindedVKeyK[2],this->bindedVKeyK[3],this->bindedVKeyK[4]);
						this->bindedKey=GLFW_KEY_UNKNOWN;
						this->bindedVKeyM=(M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_);
						this->bindedVKeyK[0]=this->bindedVKeyK[1]=this->bindedVKeyK[2]=this->bindedVKeyK[3]=this->bindedVKeyK[4]=0;
						this->scrollToBottom=true;
					}
				if (couldNotBind){
					if (ImGui::BeginItemTooltip()){
						if (this->bindKey) ImGui::Text("Touche en cours de liaison");
						else if (this->bindedKey==GLFW_KEY_UNKNOWN) ImGui::Text("Pas de touches liées");
						else if (this->translationKeyTableM[this->bindedKey]!=(M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_)) ImGui::Text("Touche déjà liée");
						else if (this->bindedVKeyM==(M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_)) ImGui::Text("Pas d'action liée à la touche");
						ImGui::EndTooltip();
					}
					ImGui::EndDisabled();
				}
				
				ImGui::SameLine();
				if (this->bindKey){
					if (ImGui::Selectable("Annuler")){
						this->bindedKey=GLFW_KEY_UNKNOWN;
						this->bindKey=false;
					}
				}
				else if (ImGui::Selectable((this->bindedKey!=GLFW_KEY_UNKNOWN)?this->getKeyName(this->bindedKey,0):"Lier une touche")) this->bindKey=true;
				
				bool shift,ctrl;
				unsigned char vkey;
				ImGui::TableSetColumnIndex(1);
				ImGui::PushID(this->tableOrder.size());
				vkey=this->bindedVKeyK[0];
				shift=(bool)(this->bindedVKeyM&M12_FLAG_N2S);
				ctrl=(bool)(this->bindedVKeyM&M12_FLAG_N2C);
				if (shift&&ctrl){
					shift=false;
					ctrl=false;
				}
				if (this->selectVKey(&vkey,&shift,&ctrl)){
					this->bindedVKeyK[0]=vkey;
					this->bindedVKeyM&=~M12_FLAG_N2N;
					if (vkey!=0){
						if (shift) this->bindedVKeyM|=M12_FLAG_N2S;
						else if (ctrl) this->bindedVKeyM|=M12_FLAG_N2C;
						else this->bindedVKeyM|=M12_FLAG_N2N;
					}
					if ((this->bindedVKeyM&M12_FLAG_S2N)==M12_FLAG_S2_){
						this->bindedVKeyK[1]=vkey;
						this->bindedVKeyM|=M12_FLAG_S2S;
					}
					if ((this->bindedVKeyM&M12_FLAG_C2N)==M12_FLAG_C2_){
						this->bindedVKeyK[2]=vkey;
						this->bindedVKeyM|=M12_FLAG_C2C;
					}
				}
				ImGui::PopID();
				
				ImGui::TableSetColumnIndex(2);
				ImGui::PushID(this->tableOrder.size()+1);
				vkey=this->bindedVKeyK[1];
				shift=(bool)(this->bindedVKeyM&M12_FLAG_S2S);
				ctrl=(bool)(this->bindedVKeyM&M12_FLAG_S2C);
				if (shift&&ctrl){
					shift=false;
					ctrl=false;
				}
				if (this->selectVKey(&vkey,&shift,&ctrl)){
					this->bindedVKeyK[1]=vkey;
					this->bindedVKeyM&=~M12_FLAG_S2N;
					if (vkey!=0){
						if (shift) this->bindedVKeyM|=M12_FLAG_S2S;
						else if (ctrl) this->bindedVKeyM|=M12_FLAG_S2C;
						else this->bindedVKeyM|=M12_FLAG_S2N;
					}
				}
				ImGui::PopID();
				
				ImGui::TableSetColumnIndex(3);
				ImGui::PushID(this->tableOrder.size()+2);
				vkey=this->bindedVKeyK[2];
				shift=(bool)(this->bindedVKeyM&M12_FLAG_C2S);
				ctrl=(bool)(this->bindedVKeyM&M12_FLAG_C2C);
				if (shift&&ctrl){
					shift=false;
					ctrl=false;
				}
				if (this->selectVKey(&vkey,&shift,&ctrl)){
					this->bindedVKeyK[2]=vkey;
					this->bindedVKeyM&=~M12_FLAG_C2N;
					if (vkey!=0){
						if (shift) this->bindedVKeyM|=M12_FLAG_C2S;
						else if (ctrl) this->bindedVKeyM|=M12_FLAG_C2C;
						else this->bindedVKeyM|=M12_FLAG_C2N;
					}
				}
				ImGui::PopID();
				
				ImGui::TableSetColumnIndex(4);
				ImGui::PushID(this->tableOrder.size()+3);
				vkey=this->bindedVKeyK[3];
				shift=(bool)(this->bindedVKeyM&M12_FLAG_A2S);
				ctrl=(bool)(this->bindedVKeyM&M12_FLAG_A2C);
				if (shift&&ctrl){
					shift=false;
					ctrl=false;
				}
				if (this->selectVKey(&vkey,&shift,&ctrl)){
					this->bindedVKeyK[3]=vkey;
					this->bindedVKeyM&=~M12_FLAG_A2N;
					if (vkey!=0){
						if (shift) this->bindedVKeyM|=M12_FLAG_A2S;
						else if (ctrl) this->bindedVKeyM|=M12_FLAG_A2C;
						else this->bindedVKeyM|=M12_FLAG_A2N;
					}
				}
				ImGui::PopID();
				
				ImGui::TableSetColumnIndex(5);
				ImGui::PushID(this->tableOrder.size()+4);
				vkey=this->bindedVKeyK[4];
				shift=(bool)(this->bindedVKeyM&M12_FLAG_SA2S);
				ctrl=(bool)(this->bindedVKeyM&M12_FLAG_SA2C);
				if (shift&&ctrl){
					shift=false;
					ctrl=false;
				}
				if (this->selectVKey(&vkey,&shift,&ctrl)){
					this->bindedVKeyK[4]=vkey;
					this->bindedVKeyM&=~M12_FLAG_SA2N;
					if (vkey!=0){
						if (shift) this->bindedVKeyM|=M12_FLAG_SA2S;
						else if (ctrl) this->bindedVKeyM|=M12_FLAG_SA2C;
						else this->bindedVKeyM|=M12_FLAG_SA2N;
					}
				}
				ImGui::PopID();
				
				ImGui::EndTable();
			}
			if (removeKey!=0){
				this->resetKey(removeKey);
			}
			
		}
		
		unsigned char InputTranslate(GLFWwindow* window, int key, int action){
			unsigned char vkey=0;
			if (key!=GLFW_KEY_UNKNOWN&&(action==GLFW_PRESS||action==GLFW_RELEASE)){
				
				if (this->bindKey){
					if (action==GLFW_PRESS){
						this->bindedKey=key;
						this->bindKey=false;
					}
					return 0;
				}
				
				KeyboardState kbs;
				
				kbs.fnct=false;
				for (int fk: fnctKeys){
					kbs.fnct=kbs.fnct||glfwGetKey(window,fk);
				}
				
				kbs.shift=false;
				for (int sk: shiftKeys){
					kbs.shift=kbs.shift||glfwGetKey(window,sk);
				}
				kbs.ctrl=false;
				for (int ck: ctrlKeys){
					kbs.ctrl=kbs.ctrl||glfwGetKey(window,ck);
				}
				
				if (this->translationKeyTableK[key][0]==0x9D||
					this->translationKeyTableK[key][0]==0xA3||
					this->translationKeyTableK[key][0]==0xAF||
					this->translationKeyTableK[key][0]==this->M12_SPECIAL_ALT_KEY){
					kbs.key=this->currentKeyboardState.key;
					vkey=this->translationKeyTableK[key][0];
				}
				else if (action==GLFW_PRESS){
					bool altgr=false;
					for (int ak: altgrKeys){
						altgr=altgr||glfwGetKey(window,ak);
					}
					if (altgr){
						if (kbs.shift){
							if ((this->translationKeyTableM[key]&M12_FLAG_SA2N)==M12_FLAG_SA2_) kbs.key=0;
							else kbs.key=this->translationKeyTableK[key][4];
							kbs.shift=((this->translationKeyTableM[key]&M12_FLAG_SA2N)==M12_FLAG_SA2S);
							kbs.ctrl=((this->translationKeyTableM[key]&M12_FLAG_SA2N)==M12_FLAG_SA2C);
						}
						else{
							if ((this->translationKeyTableM[key]&M12_FLAG_A2N)==M12_FLAG_A2_) kbs.key=0;
							else kbs.key=this->translationKeyTableK[key][3];
							kbs.shift=((this->translationKeyTableM[key]&M12_FLAG_A2N)==M12_FLAG_A2S);
							kbs.ctrl=((this->translationKeyTableM[key]&M12_FLAG_A2N)==M12_FLAG_A2C);
						}
					}
					else{
						if (kbs.shift==kbs.ctrl){
							if ((this->translationKeyTableM[key]&M12_FLAG_N2N)==M12_FLAG_N2_) kbs.key=0;
							else kbs.key=this->translationKeyTableK[key][0];
							kbs.shift=((this->translationKeyTableM[key]&M12_FLAG_N2N)==M12_FLAG_N2S);
							kbs.ctrl=((this->translationKeyTableM[key]&M12_FLAG_N2N)==M12_FLAG_N2C);
						}
						else if (kbs.shift){
							if ((this->translationKeyTableM[key]&M12_FLAG_S2N)==M12_FLAG_S2_) kbs.key=0;
							else kbs.key=this->translationKeyTableK[key][1];
							kbs.shift=((this->translationKeyTableM[key]&M12_FLAG_S2N)==M12_FLAG_S2S);
							kbs.ctrl=((this->translationKeyTableM[key]&M12_FLAG_S2N)==M12_FLAG_S2C);
						}
						else{
							if ((this->translationKeyTableM[key]&M12_FLAG_C2N)==M12_FLAG_C2_) kbs.key=0;
							else kbs.key=this->translationKeyTableK[key][2];
							kbs.shift=((this->translationKeyTableM[key]&M12_FLAG_C2N)==M12_FLAG_C2S);
							kbs.ctrl=((this->translationKeyTableM[key]&M12_FLAG_C2N)==M12_FLAG_C2C);
						}
					}
					vkey=kbs.key;
				}
				this->keyboardTransition(kbs);
			}
			return vkey;
		}
		
		void toogleHandset(){
			this->p_keyboard->phoneHandsetState.store(!this->p_keyboard->phoneHandsetState.load(std::memory_order_relaxed),std::memory_order_relaxed);//not thread safe (with Keyboard::Reset()) but te consequences are not a huge issue
		}
		
		void KeyboardAzertyWindow(){
			if (!this->showAzertyKeyboard) return;
			
			ImGui::SetNextWindowPos(this->azertyKeyboardPosition, ImGuiCond_Appearing, ImVec2(0.5, 0.5));
			
			int bs=ImGui::CalcTextSize(" ").x*5+2*ImGui::GetStyle().FramePadding.x;
			bool ctrl=this->getVKeyState(0x9D);
			bool shift=this->getVKeyState(0xAF);
			bool activated=(ctrl!=shift);
			ctrl=ctrl&activated;
			shift=shift&activated;
			
			ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(0.5,0.5,0.5,0.2));
			ImGui::Begin("##keyboard_azerty",NULL,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6,0.6,0.6,1));
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0.7));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1,0.1,0.1,1));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2,0.2,0.2,1));
			
			activated=this->getVKeyState(0xB3);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("1",ImVec2(bs,0));
			else ImGui::Button("&",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xB3,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xB3,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xB1);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("2",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("Beta",ImVec2(bs,0));
			else ImGui::Button("é",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xB1,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xB1,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xA7);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("3",ImVec2(bs,0));
			else ImGui::Button("\"",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xA7,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xA7,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xA1);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("4",ImVec2(bs,0));
			else ImGui::Button("'",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xA1,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xA1,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x91);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("5",ImVec2(bs,0));
			else ImGui::Button("(",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x91,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x91,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x81);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("6",ImVec2(bs,0));
			else ImGui::Button("-",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x81,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x81,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x71);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("7",ImVec2(bs,0));
			else ImGui::Button("è",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x71,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x71,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x61);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("8",ImVec2(bs,0));
			else ImGui::Button("!",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x61,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x61,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x51);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("9",ImVec2(bs,0));
			else ImGui::Button("ç",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x51,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x51,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x53);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("0",ImVec2(bs,0));
			else ImGui::Button("à",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x53,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x53,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x37);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("°",ImVec2(bs,0));
			else ImGui::Button(")",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x37,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x37,false);
			
			ImGui::BeginGroup();
			
			activated=this->getVKeyState(0xBB);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("A",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xBB,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xBB,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xB7);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Z",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xB7,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xB7,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xB9);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("E",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xB9,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xB9,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xA9);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("R",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xA9,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xA9,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x97);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("T",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x97,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x97,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x87);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Y",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x87,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x87,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x77);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("U",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x77,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x77,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x67);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("Tab",ImVec2(bs,0));
			else ImGui::Button("I",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x67,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x67,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x69);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("O",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x69,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x69,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x57);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("P",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x57,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x57,false);
			
			activated=this->getVKeyState(0xBF);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Q",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xBF,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xBF,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xBD);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("S",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xBD,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xBD,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xAB);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("D",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xAB,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xAB,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x99);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("F",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x99,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x99,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x8B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("G",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x8B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x8B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x89);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("BS",ImVec2(bs,0));
			else ImGui::Button("H",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x89,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x89,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x79);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("LF",ImVec2(bs,0));
			else ImGui::Button("J",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x79,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x79,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x6B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("K",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x6B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x6B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x59);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("L",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x59,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x59,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x3B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("M",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x3B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x3B,false);
			
			ImGui::EndGroup();
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x39);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("\\--",ImVec2(bs,2*(ImGui::CalcTextSize(" ").y+2*ImGui::GetStyle().FramePadding.y)+ImGui::GetStyle().ItemSpacing.y));
			else if (ctrl) ImGui::Button("E.Pg",ImVec2(bs,2*(ImGui::CalcTextSize(" ").y+2*ImGui::GetStyle().FramePadding.y)+ImGui::GetStyle().ItemSpacing.y));
			else ImGui::Button("<-'",ImVec2(bs,2*(ImGui::CalcTextSize(" ").y+2*ImGui::GetStyle().FramePadding.y)+ImGui::GetStyle().ItemSpacing.y));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x39,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x39,false);
			
			activated=this->getVKeyState(0xAF);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("^##shift",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()){
				this->setVKeyState(0xAF,!this->getVKeyState(0xAF));
			}
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0xAD);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("W",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xAD,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xAD,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x9B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("Can",ImVec2(bs,0));
			else ImGui::Button("X",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x9B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x9B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x8D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("C",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x8D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x8D,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x8F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("V",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x8F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x8F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x7D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("B",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x7D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x7D,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x7B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("N",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x7B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x7B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x6F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("?",ImVec2(bs,0));
			else ImGui::Button(",",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x6F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x6F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x6D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button(".",ImVec2(bs,0));
			else ImGui::Button(";",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x6D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x6D,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x5B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("Sup.L",ImVec2(bs,0));
			else ImGui::Button("^",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x5B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x5B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x3D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("/",ImVec2(bs,0));
			else ImGui::Button(":",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x3D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x3D,false);
			
			activated=this->getVKeyState(0x9F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Mn/Mj",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x9F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x9F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x9D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Ctrl",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()){
				this->setVKeyState(0x9D,!this->getVKeyState(0x9D));
			}
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x7F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("##space",ImVec2(6*bs+5*ImGui::GetStyle().ItemSpacing.x,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x7F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x7F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x5D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("Sup.C",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("Del",ImVec2(bs,0));
			else ImGui::Button("<",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x5D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x5D,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x5F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("Ins.L",ImVec2(bs,0));
			else ImGui::Button("v",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x5F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x5F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x3F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("Ins.C",ImVec2(bs,0));
			else ImGui::Button(">",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x3F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x3F,false);
			
			ImGui::PopStyleColor(4);
			
			ImGui::End();
			ImGui::PopStyleColor();
		}
		
		void KeyboardTeletelWindow(){
			if (!this->showTeletelKeyboard) return;
			
			ImGui::SetNextWindowPos(this->teletelKeyboardPosition, ImGuiCond_Appearing, ImVec2(0.5, 0.5));
			
			int bs=ImGui::CalcTextSize(" ").x*5+2*ImGui::GetStyle().FramePadding.x;
			int bl=ImGui::CalcTextSize(" ").x*10+2*ImGui::GetStyle().FramePadding.x;
			bool ctrl=this->getVKeyState(0x9D);
			bool shift=this->getVKeyState(0xAF);
			bool activated=(ctrl!=shift);
			ctrl=ctrl&activated;
			shift=shift&activated;
			
			ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(0.5,0.5,0.5,0.2));
			ImGui::Begin("##keyboard_teletel",NULL,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6,0.6,0.6,1));
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0.7));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1,0.1,0.1,1));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2,0.2,0.2,1));
			ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0,0.5));
			
			activated=this->getVKeyState(0xB5);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("Brk",ImVec2(bl,0));
			else ImGui::Button("Connex/Fin",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xB5,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xB5,false);
			
			ImGui::SameLine();
			ImGui::Text("  ");
			ImGui::SameLine();
			ImGui::BeginGroup();
			
			activated=this->getVKeyState(0xA5);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Esc",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0xA5,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0xA5,false);
			
			activated=this->getVKeyState(0xA3);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Fnct",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()){
				this->setVKeyState(0xA3,!this->getVKeyState(0xA3));
			}
			
			ImGui::EndGroup();
			ImGui::SameLine();
			ImGui::BeginGroup();
			
			activated=this->getVKeyState(0x95);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("^",ImVec2(bl,0));
			else ImGui::Button("Sommaire",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x95,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x95,false);
			
			activated=this->getVKeyState(0x93);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("¨",ImVec2(bl,0));
			else ImGui::Button("Guide",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x93,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x93,false);
			
			ImGui::EndGroup();
			ImGui::SameLine();
			ImGui::BeginGroup();
			
			activated=this->getVKeyState(0x85);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("£",ImVec2(bl,0));
			else ImGui::Button("Annulation",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x85,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x85,false);
			
			activated=this->getVKeyState(0x83);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("ù",ImVec2(bl,0));
			else ImGui::Button("Correction",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x83,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x83,false);
			
			ImGui::EndGroup();
			ImGui::SameLine();
			ImGui::BeginGroup();
			
			activated=this->getVKeyState(0x75);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("\xC2\x8C",ImVec2(bl,0));
			else ImGui::Button("Retour",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x75,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x75,false);
			
			activated=this->getVKeyState(0x73);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (ctrl) ImGui::Button("@",ImVec2(bl,0));
			else ImGui::Button("Suite",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x73,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x73,false);
			
			ImGui::EndGroup();
			ImGui::SameLine();
			ImGui::BeginGroup();
			
			activated=this->getVKeyState(0x65);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("\xC2\x9C",ImVec2(bl,0));
			else if (ctrl) ImGui::Button("{",ImVec2(bl,0));
			else ImGui::Button("Répétition",ImVec2(bl,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x65,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x65,false);
			
			ImVec4 cyan=ImVec4(0.,240./255.,160./255.,1);
			ImVec4 cyan_t=cyan;
			cyan_t.w=0.7;
			ImGui::PushStyleColor(ImGuiCol_Button, cyan_t);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, cyan);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, cyan);
			activated=this->getVKeyState(0x63);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			else ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4,0.4,0.4,1));
			if (ctrl) ImGui::Button("}",ImVec2(bl,0));
			else ImGui::Button("Envoi",ImVec2(bl,0));
			ImGui::PopStyleColor(4);
			if(ImGui::IsItemActivated()) this->setVKeyState(0x63,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x63,false);
			
			ImGui::EndGroup();
			ImGui::SameLine();
			ImGui::Text("  ");
			ImGui::SameLine();
			ImGui::PopStyleVar();
			
			activated=this->getVKeyState(0x55);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("o\xC2\xAC",ImVec2(bs,0));
			else ImGui::Button("(')",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x55,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x55,false);
			
			ImGui::PopStyleColor(4);
			
			ImGui::End();
			ImGui::PopStyleColor();
		}
		
		void KeyboardPhoneWindow(){
			if (!this->showPhoneKeyboard) return;
			
			ImGui::SetNextWindowPos(this->phoneKeyboardPosition, ImGuiCond_Appearing, ImVec2(0.5, 0.5));
			
			int bs=ImGui::CalcTextSize(" ").x*5+2*ImGui::GetStyle().FramePadding.x;
			bool shift=this->getVKeyState(0xAF);
			bool ctrl=this->getVKeyState(0x9D);
			bool activated=(ctrl!=shift);
			shift=shift&activated;
			ctrl=ctrl&activated;
			
			ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(0.5,0.5,0.5,0.2));
			ImGui::Begin("##keyboard_phone",NULL,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_AlwaysAutoResize);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6,0.6,0.6,1));
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0.7));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1,0.1,0.1,1));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2,0.2,0.2,1));
			
			activated=this->getVKeyState(0x25);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("\xC2\xB7\xC2\xB7""/""\xC2\xB7\xC2\xB7",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x25,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x25,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x35);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("<=> | <]))",ImVec2(2*bs+ImGui::GetStyle().ItemSpacing.x,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x35,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x35,false);
			
			activated=this->getVKeyState(0x45);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("Impr.",ImVec2(bs,0));
			else ImGui::Button("(_)",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x45,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x45,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x15);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Bis",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x15,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x15,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x33);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("[|]>",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x33,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x33,false);
			
			activated=this->getVKeyState(0x23);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("<]+",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x23,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x23,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x13);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("<]-",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x13,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x13,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x31);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			ImGui::Button("Mem",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x31,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x31,false);
			
			activated=this->getVKeyState(0x27);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("<",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("{",ImVec2(bs,0));
			else ImGui::Button("1",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x27,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x27,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x17);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button(">",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("|",ImVec2(bs,0));
			else ImGui::Button("2",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x17,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x17,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x21);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("\\",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("}",ImVec2(bs,0));
			else ImGui::Button("3",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x21,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x21,false);
			
			activated=this->getVKeyState(0x19);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("$",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("¯",ImVec2(bs,0));
			else ImGui::Button("4",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x19,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x19,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x29);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("%",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("\xC2\x97",ImVec2(bs,0));
			else ImGui::Button("5",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x29,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x29,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x11);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("§",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("_",ImVec2(bs,0));
			else ImGui::Button("6",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x11,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x11,false);
			
			activated=this->getVKeyState(0x2B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("+",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("÷",ImVec2(bs,0));
			else ImGui::Button("7",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x2B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x2B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x1B);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("=",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("<",ImVec2(bs,0));
			else ImGui::Button("8",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x1B,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x1B,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x2D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("_",ImVec2(bs,0));
			else if (ctrl) ImGui::Button(">",ImVec2(bs,0));
			else ImGui::Button("9",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x2D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x2D,false);
			
			activated=this->getVKeyState(0x1F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("[",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("±",ImVec2(bs,0));
			else ImGui::Button("*",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x1F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x1F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x2F);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("^",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("°",ImVec2(bs,0));
			else ImGui::Button("0",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x2F,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x2F,false);
			
			ImGui::SameLine();
			
			activated=this->getVKeyState(0x1D);
			if (activated) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,1));
			if (shift) ImGui::Button("]",ImVec2(bs,0));
			else if (ctrl) ImGui::Button("v",ImVec2(bs,0));
			else ImGui::Button("#",ImVec2(bs,0));
			if (activated) ImGui::PopStyleColor();
			if(ImGui::IsItemActivated()) this->setVKeyState(0x1D,true);
			if(ImGui::IsItemDeactivated()) this->setVKeyState(0x1D,false);
			
			ImGui::PopStyleColor(4);
			
			ImGui::End();
			ImGui::PopStyleColor();
			
		}
		
		void setKeyboard(Keyboard* kb){
			this->p_keyboard=kb;
		}
		
		void PopupVirtualKeyboardWidget(){
			ImGui::SeparatorText("Clavier virtuel");
			ImGuiIO& io=ImGui::GetIO();
			if (ImGui::Checkbox("Touches télétel",&(this->showTeletelKeyboard))){
				if (this->showTeletelKeyboard&&ImGui::IsMousePosValid()){
					this->teletelKeyboardPosition[0]=io.MousePos.x;
					this->teletelKeyboardPosition[1]=io.MousePos.y;
				}
			}
			if (ImGui::Checkbox("Touches téléphoniques",&(this->showPhoneKeyboard))){
				if (this->showPhoneKeyboard&&ImGui::IsMousePosValid()){
					this->phoneKeyboardPosition[0]=io.MousePos.x;
					this->phoneKeyboardPosition[1]=io.MousePos.y;
				}
			}
			if (ImGui::Checkbox("Touches azerty",&(this->showAzertyKeyboard))){
				if (this->showAzertyKeyboard&&ImGui::IsMousePosValid()){
					this->azertyKeyboardPosition[0]=io.MousePos.x;
					this->azertyKeyboardPosition[1]=io.MousePos.y;
				}
			}
		}
		
		void VirtualKeyboardWidget(){
			if (ImGui::TreeNode("Clavier virtuel")){
				if (ImGui::Checkbox("Afficher les touches télétel",&(this->showTeletelKeyboard))){
					if (this->showTeletelKeyboard){
						this->teletelKeyboardPosition=ImGui::GetMainViewport()->GetCenter();
					}
				}
				if (ImGui::Checkbox("Afficher les touches téléphoniques",&(this->showPhoneKeyboard))){
					if (this->showPhoneKeyboard){
						this->phoneKeyboardPosition=ImGui::GetMainViewport()->GetCenter();
					}
				}
				if (ImGui::Checkbox("Afficher les touches azerty",&(this->showAzertyKeyboard))){
					if (this->showAzertyKeyboard){
						this->azertyKeyboardPosition=ImGui::GetMainViewport()->GetCenter();
					}
				}
				
				if (this->p_keyboard!=NULL){
					bool state=this->p_keyboard->phoneHandsetState.load(std::memory_order_relaxed);
					if(ImGui::Button(state?"Racrocher le combiné téléphonique":"Décrocher le combiné téléphonique")) this->p_keyboard->phoneHandsetState.store(!state,std::memory_order_relaxed);
				}
				ImGui::TreePop();
			}
		}
	private:
		bool showTeletelKeyboard=false;
		ImVec2 teletelKeyboardPosition;
		bool showPhoneKeyboard=false;
		ImVec2 phoneKeyboardPosition;
		bool showAzertyKeyboard=false;
		ImVec2 azertyKeyboardPosition;
	
		
		unsigned short translationKeyTableM[GLFW_KEY_LAST+1]={0};
		unsigned char translationKeyTableK[GLFW_KEY_LAST+1][5]={0};
		std::vector<int> shiftKeys,ctrlKeys,fnctKeys,altgrKeys;
		std::vector<int> tableOrder;
		char keyName[11]={0};
		
		int bindedKey=GLFW_KEY_UNKNOWN;
		unsigned char bindedVKeyK[5]={0};
		unsigned short bindedVKeyM=0;
		bool bindKey=false;
		bool scrollToBottom=false;
		
		std::atomic_bool VKeyState[88]={false};
		Keyboard* p_keyboard=NULL;
		
		struct KeyboardState{
			bool fnct;
			bool ctrl;
			bool shift;
			unsigned char key=0;//simulate keyboard 1KRO + fnct/ctrl/shift / not the same as the real hardware but needed for compatibility
		};
		KeyboardState currentKeyboardState;
		
		const char* getM12KeyName(unsigned char key,bool shift=false,bool ctrl=false){//follow command numbers for simplification
			static const char* const KN_[]={"Pavé 6","Volume -","Bis","Pavé 2","Pavé 4","Pavé 8","Pavé #","Pavé *","Pavé 3","Volume +","Appel Express","Pavé 1","Pavé 5","Pavé 7","Pavé 9","Pavé 0","Mem","Appel Répertoire","Haut Parleur",")","Entrée","m",":","Droite","(ID 0x41)","(ID 0x43)","Appel Annuaire","(ID 0x47)","(ID 0x49)","(ID 0x4B)","(ID 0x4D)","(ID 0x4F)","ç","à","On/Off","p","l","Haut","Gauche","Bas","!","Envoi","Répétition","i","o","k",";",",","è","Suite","Retour","u","j","n","b","Espace","-","Correction","Annulation","y","h","g","c","v","(","Guide","Sommaire","t","f","x","Ctrl","Min/Maj","'","Fnct","Esc","\"","r","d","w","Shift","é","&","Connex/Fin","z","e","a","s","q"};
			static const char* const KNS[]={"§","(Volume -)","(Bis)",">","$","=","]","[","\\","(Volume +)","(Appel Express)","<","%","+","_","Flèche Haut","(Mem)","(Appel Répertoire)","(Haut Parleur)","°","Origine","M","/","Insertion Caractère","(ID 0x41)","(ID 0x43)","Immpression Ecran","(ID 0x47)","(ID 0x49)","(ID 0x4B)","(ID 0x4D)","(ID 0x4F)","9","0","Verrouillage","P","L","Suppression Ligne","Suppression Caractère","Insertion Ligne","8","Envoi","\xC2\x9C","I","O","K",".","?","7","Suite","Retour","U","J","N","B","Espace","6","Correction","Annulation","Y","H","G","C","V","5","Guide","Sommaire","T","F","X","Ctrl","Min/Maj","4","Fnct","Esc","3","R","D","W","Shift","2","1","Connex/Fin","Z","E","A","S","Q"};
			static const char* const KNC[]={"_","(Volume -)","(Bis)","|","¯","Flèche Gauche","Flèche Bas","±","}","Volume +","Appel Express","{","\xC2\x97","÷","Flèche Droite","°","(Mem)","(Appel Répertoire)","(Haut Parleur)","( ) )","Effacement Page","0/D","0/A","(Droite)","(ID 0x41)","(ID 0x43)","(Appel Annuaire)","(ID 0x47)","(ID 0x49)","(ID 0x4B)","(ID 0x4D)","(ID 0x4F)","(ç)","(à)","(On/Off)","1/0","0/C","(Haut)","Del","(Bas)","1/F","}","{","Tab","0/F","0/B","0/B","1/C","(è)","@","\xC2\x8C","1/5","LF","0/E","0/2","Espace","1/D","ù","£","1/9","BS","0/7","0/3","1/6","( ( )","¨","^","1/4","0/6","Can","Ctrl","Min/Maj","0/0","Fnct","(Esc)","1/E","1/2","0/4","1/7","Shift","Beta","(&)","Break","1/A","0/5","0/1","1/3","1/1"};
			static const char* const KNSPE[]={"Menu émulateur","Impression d'écran","Plein écran","Combiné téléphonique","AltGr"};
			if (shift&&ctrl){
				shift=false;
				ctrl=false;
			}
			if (!(bool)(key&1)) return NULL;
			key=(key>>1)-8;
			if (ctrl){
				if (key<sizeof(KNC)/sizeof(KNC[0])) return KNC[key];
				key-=sizeof(KNC)/sizeof(KNC[0]);
			}
			else if (shift){
				if (key<sizeof(KNS)/sizeof(KNS[0])) return KNS[key];
				key-=sizeof(KNS)/sizeof(KNS[0]);
			}
			else{
				if (key<sizeof(KN_)/sizeof(KN_[0])) return KN_[key];
				key-=sizeof(KN_)/sizeof(KN_[0]);
			}
			if (key>=sizeof(KNSPE)/sizeof(KNSPE[0])) return NULL;
			return KNSPE[key];
		}
		
		const char* getKeyName(int key, int scancode){
			static const char* const KN[]={"F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12","F13","F4","F15","F16","F17","F18","F19","F20","F21","F22","F23","F24","F25","Echap","Entrée","Tab","Ret Arr","Insert","Suppr","Droite","Gauche","Bas","Haut","Page -","Page +","Origine","Fin","Verr Maj","Defil","Verr Num","Impr Ecran","Pause","Maj","Ctrl","Alt","Maj Droite","Ctrl Droite","Altgr","Espace","Menu","Super","Super Droite","Pavé 0","Pavé 1","Pavé 2","Pavé 3","Pavé 4","Pavé 5","Pavé 6","Pavé 7","Pavé 8","Pavé 9","Pavé .","Pavé /","Pavé *","Pavé -","Pavé +","Pavé Entrée","Pavé ="};
			switch (key){
				case GLFW_KEY_F1:return KN[0];
				case GLFW_KEY_F2:return KN[1];
				case GLFW_KEY_F3:return KN[2];
				case GLFW_KEY_F4:return KN[3];
				case GLFW_KEY_F5:return KN[4];
				case GLFW_KEY_F6:return KN[5];
				case GLFW_KEY_F7:return KN[6];
				case GLFW_KEY_F8:return KN[7];
				case GLFW_KEY_F9:return KN[8];
				case GLFW_KEY_F10:return KN[9];
				case GLFW_KEY_F11:return KN[10];
				case GLFW_KEY_F12:return KN[11];
				case GLFW_KEY_F13:return KN[12];
				case GLFW_KEY_F14:return KN[13];
				case GLFW_KEY_F15:return KN[14];
				case GLFW_KEY_F16:return KN[15];
				case GLFW_KEY_F17:return KN[16];
				case GLFW_KEY_F18:return KN[17];
				case GLFW_KEY_F19:return KN[18];
				case GLFW_KEY_F20:return KN[19];
				case GLFW_KEY_F21:return KN[20];
				case GLFW_KEY_F22:return KN[21];
				case GLFW_KEY_F23:return KN[22];
				case GLFW_KEY_F24:return KN[23];
				case GLFW_KEY_F25:return KN[24];
				case GLFW_KEY_ESCAPE:return KN[25];
				case GLFW_KEY_ENTER:return KN[26];
				case GLFW_KEY_TAB:return KN[27];
				case GLFW_KEY_BACKSPACE:return KN[28];
				case GLFW_KEY_INSERT:return KN[29];
				case GLFW_KEY_DELETE:return KN[30];
				case GLFW_KEY_RIGHT:return KN[31];
				case GLFW_KEY_LEFT:return KN[32];
				case GLFW_KEY_DOWN:return KN[33];
				case GLFW_KEY_UP:return KN[34];
				case GLFW_KEY_PAGE_UP:return KN[35];
				case GLFW_KEY_PAGE_DOWN:return KN[36];
				case GLFW_KEY_HOME:return KN[37];
				case GLFW_KEY_END:return KN[38];
				case GLFW_KEY_CAPS_LOCK:return KN[39];
				case GLFW_KEY_SCROLL_LOCK:return KN[40];
				case GLFW_KEY_NUM_LOCK:return KN[41];
				case GLFW_KEY_PRINT_SCREEN:return KN[42];
				case GLFW_KEY_PAUSE:return KN[43];
				case GLFW_KEY_LEFT_SHIFT:return KN[44];
				case GLFW_KEY_LEFT_CONTROL:return KN[45];
				case GLFW_KEY_LEFT_ALT:return KN[46];
				case GLFW_KEY_RIGHT_SHIFT:return KN[47];
				case GLFW_KEY_RIGHT_CONTROL:return KN[48];
				case GLFW_KEY_RIGHT_ALT:return KN[49];
				case GLFW_KEY_SPACE:return KN[50];
				case GLFW_KEY_MENU:return KN[51];
				case GLFW_KEY_LEFT_SUPER:return KN[52];
				case GLFW_KEY_RIGHT_SUPER:return KN[53];
				case GLFW_KEY_KP_0:return KN[54];
				case GLFW_KEY_KP_1:return KN[55];
				case GLFW_KEY_KP_2:return KN[56];
				case GLFW_KEY_KP_3:return KN[57];
				case GLFW_KEY_KP_4:return KN[58];
				case GLFW_KEY_KP_5:return KN[59];
				case GLFW_KEY_KP_6:return KN[60];
				case GLFW_KEY_KP_7:return KN[61];
				case GLFW_KEY_KP_8:return KN[62];
				case GLFW_KEY_KP_9:return KN[63];
				case GLFW_KEY_KP_DECIMAL:return KN[64];
				case GLFW_KEY_KP_DIVIDE:return KN[65];
				case GLFW_KEY_KP_MULTIPLY:return KN[66];
				case GLFW_KEY_KP_SUBTRACT:return KN[67];
				case GLFW_KEY_KP_ADD:return KN[68];
				case GLFW_KEY_KP_ENTER:return KN[69];
				case GLFW_KEY_KP_EQUAL:return KN[70];
				default:
				{
					const char* name=glfwGetKeyName(key,scancode);
					if (name==NULL||(name[0]<=0x20&&name[0]>=0)){
						snprintf(this->keyName,sizeof(this->keyName),"0x%08X",scancode);
						return this->keyName;
					}
					return name;
				}
			}
			
		}
		
		bool selectVKey(unsigned char* vkey, bool* shift, bool* ctrl){
			constexpr unsigned char keyOrder[]={0x55,0xA5,0xA3,0x63,0x75,0x65,0x93,0x85,0x95,0x83,0x73,0xB5,0x31,0x35,0x23,0x13,0x45,0x33,0x25,0x15,0x27,0x17,0x21,0x19,0x29,0x11,0x2B,0x1B,0x2D,0x2F,0x1F,0x1D,0x6F,0x6D,0x3D,0xB3,0xB1,0xA7,0xA1,0x91,0x81,0x71,0x61,0x51,0x53,0x37,0x7F,0xBB,0x7D,0x8D,0xAB,0xB9,0x99,0x8B,0x89,0x67,0x79,0x6B,0x59,0x3B,0x7B,0x69,0x57,0xBF,0xA9,0xBD,0x97,0x77,0x8F,0xAD,0x9B,0x87,0xB7,0x5B,0x5D,0x5F,0x3F,0x39,0xAF,0x9D,0x9F,0x41,0x43,0x47,0x49,0x4B,0x4D,0x4F};
			bool update=false;
			if (*vkey==0){
				if (ImGui::Selectable("Ajouter une action")) ImGui::OpenPopup("vkey_select_popup");
			}
			else if (ImGui::Selectable(this->getM12KeyName(*vkey,*shift,*ctrl))) ImGui::OpenPopup("vkey_select_popup");
			if (ImGui::BeginPopup("vkey_select_popup")){
				ImGui::Text("Modificateur:");
				static int e = 0;
				ImGui::RadioButton("- ", &e, 0);
				ImGui::SameLine();
				ImGui::RadioButton("Shift ", &e, 1);
				ImGui::SameLine();
				ImGui::RadioButton("Ctrl ", &e, 2);
				ImGui::SameLine();
				ImGui::RadioButton("Autre ", &e, 3);
				ImGui::Separator();
				if (ImGui::BeginTable("Actions",8,ImGuiTableFlags_Borders|ImGuiTableFlags_NoHostExtendX,ImVec2(0, 0))){
					int p=0;
					if (e==3){
						*shift=false;
						*ctrl=false;
						ImGui::TableNextRow();
						ImGui::TableSetColumnIndex(0);
						p++;
						p&=7;
						if (ImGui::Selectable("Pas d'action")){
							*vkey=0;
							update=true;
						}
						for (int i=0xC1;i<256;i+=2){
							const char* vkn=this->getM12KeyName(i,false,false);
							if (vkn!=NULL){
								if (p==0) ImGui::TableNextRow();
								ImGui::TableSetColumnIndex(p);
								p++;
								p&=7;
								ImGui::PushID(i);
								if (ImGui::Selectable(vkn)){
									*vkey=i;
									update=true;
								}
								ImGui::PopID();
							}
						}
						
					}
					else{
						if (e==1){
							*shift=true;
							*ctrl=false;
						}
						else if (e==2){
							*shift=false;
							*ctrl=true;
						}
						else{
							*shift=false;
							*ctrl=false;
						}
						for (unsigned char i: keyOrder){
							const char* vkn=this->getM12KeyName(i,*shift,*ctrl);
							if (vkn!=NULL){
								if (p==0) ImGui::TableNextRow();
								ImGui::TableSetColumnIndex(p);
								p++;
								p&=7;
								ImGui::PushID(i);
								if (ImGui::Selectable(vkn)){
									*vkey=i;
									update=true;
								}
								ImGui::PopID();
							}
						}
					}
					ImGui::EndTable();
				}
				ImGui::EndPopup();
			}
			return update;
		}
		
		void eraseTable(){
			memset(this->translationKeyTableM,M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_,sizeof(this->translationKeyTableM));
			memset(this->translationKeyTableK,0,sizeof(this->translationKeyTableK));
			this->shiftKeys.clear();
			this->ctrlKeys.clear();
			this->fnctKeys.clear();
			this->altgrKeys.clear();
			this->tableOrder.clear();
		}
		
		void setKey(int key, unsigned short flags, unsigned char N, unsigned char S, unsigned char C, unsigned char A, unsigned char SA){
			if (key>GLFW_KEY_LAST||key<0) return;
			this->resetKey(key);
			this->tableOrder.push_back(key);
			if (N==0x9D||N==0xA3||N==0xAF||N==this->M12_SPECIAL_ALT_KEY){//virtual modifier key or AltGr
				if (N==0x9D) this->ctrlKeys.push_back(key);
				else if (N==0xA3) this->fnctKeys.push_back(key);
				else if (N==0xAF) this->shiftKeys.push_back(key);
				else this->altgrKeys.push_back(key);
				this->translationKeyTableM[key]=M12_FLAG_N2N|M12_FLAG_S2S|M12_FLAG_C2C|M12_FLAG_A2N|M12_FLAG_SA2N;
				this->translationKeyTableK[key][0]=this->translationKeyTableK[key][1]=this->translationKeyTableK[key][2]=this->translationKeyTableK[key][3]=this->translationKeyTableK[key][4]=N;
			}
			else{
				this->translationKeyTableM[key]=flags;
				this->translationKeyTableK[key][0]=N;
				this->translationKeyTableK[key][1]=S;
				this->translationKeyTableK[key][2]=C;
				this->translationKeyTableK[key][3]=A;
				this->translationKeyTableK[key][4]=SA;
			}
		}
		
		void resetKey(int key){
			this->tableOrder.erase(std::remove(this->tableOrder.begin(),this->tableOrder.end(),key),this->tableOrder.end());
			if (this->translationKeyTableK[key][0]==0x9D) this->ctrlKeys.erase(std::remove(this->ctrlKeys.begin(),this->ctrlKeys.end(),key),this->ctrlKeys.end());
			else if (this->translationKeyTableK[key][0]==0xA3) this->fnctKeys.erase(std::remove(this->fnctKeys.begin(),this->fnctKeys.end(),key),this->fnctKeys.end());
			else if (this->translationKeyTableK[key][0]==0xAF) this->shiftKeys.erase(std::remove(this->shiftKeys.begin(),this->shiftKeys.end(),key),this->shiftKeys.end());
			else if (this->translationKeyTableK[key][0]==this->M12_SPECIAL_ALT_KEY) this->altgrKeys.erase(std::remove(this->altgrKeys.begin(),this->altgrKeys.end(),key),this->altgrKeys.end());
			this->translationKeyTableM[key]=M12_FLAG_N2_|M12_FLAG_S2_|M12_FLAG_C2_|M12_FLAG_A2_|M12_FLAG_SA2_;
			this->translationKeyTableK[key][0]=this->translationKeyTableK[key][1]=this->translationKeyTableK[key][2]=this->translationKeyTableK[key][3]=this->translationKeyTableK[key][4]=0;
		}
		
		void setVKeyState(unsigned char code,bool state){
			unsigned char i=(code-0x10)>>1;
			if (i>=sizeof(this->VKeyState)/sizeof(this->VKeyState[0])||!(bool)(code&1)) return;
			if (state!=this->VKeyState[i].load(std::memory_order_relaxed)){
				if (this->p_keyboard!=NULL){
					this->p_keyboard->queueKey(code,state);
				}
			}
			this->VKeyState[i].store(state,std::memory_order_relaxed);
		}
		bool getVKeyState(unsigned char code){
			return this->VKeyState[(code-0x10)>>1].load(std::memory_order_relaxed);
		}
		void keyboardTransition(KeyboardState to){
			if (this->currentKeyboardState.key!=to.key&&this->currentKeyboardState.key>=0x11&&this->currentKeyboardState.key<=0xBF&&(bool)(this->currentKeyboardState.key&1)){
				this->setVKeyState(this->currentKeyboardState.key,false);
			}
			if (this->currentKeyboardState.fnct!=to.fnct){
				this->setVKeyState(0xA3,to.fnct);
			}
			if (this->currentKeyboardState.ctrl!=to.ctrl){
				this->setVKeyState(0x9D,to.ctrl);
			}
			if (this->currentKeyboardState.shift!=to.shift){
				this->setVKeyState(0xAF,to.shift);
			}
			if (this->currentKeyboardState.key!=to.key&&to.key>=0x11&&to.key<=0xBF&&(bool)(to.key&1)){
				this->setVKeyState(to.key,true);
			}
			this->currentKeyboardState=to;
		}
};
#endif
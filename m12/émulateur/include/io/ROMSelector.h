#ifndef ROM_SELECTOR_H
#define ROM_SELECTOR_H
#include <mutex>
#include <cstring>
#include <cstdio>
#include "circuit/MemoryManagerInterface.h"
#include "io/NotificationServer.h"
#include "circuit/ROM_256k.h"
#include "cJSON/cJSON.h"
class ROMLoader: public MemoryManager{
	public:
		~ROMLoader(){
			std::lock_guard<std::mutex> lock(this->romMutex);
			if (this->romFile!=NULL) fclose(this->romFile);
			this->romFile=NULL;
		}
		void loadMemory(unsigned char* m) override final{
			memset(m,0x00,EROM_SIZE);
			size_t l=EROM_SIZE;
			{
				std::lock_guard<std::mutex> lock(this->romMutex);
				if (this->romFile!=NULL){
					fseek(this->romFile,0,SEEK_SET);
					l=fread(m,sizeof(unsigned char),EROM_SIZE,this->romFile);
				}
			}
			if (l<=(EROM_SIZE>>2)) memcpy(&(m[EROM_SIZE>>2]),m,EROM_SIZE>>2);
			if (l<=(EROM_SIZE>>1)) memcpy(&(m[EROM_SIZE>>1]),m,EROM_SIZE>>1);
		}
		
	protected:
		bool loadROMFile(const char* r){
			std::lock_guard<std::mutex> lock(this->romMutex);
			if (this->romFile!=NULL) fclose(this->romFile);
			this->romFile=fopen(r,"rb");
			if (this->romFile==NULL){
				getNotificationServer()->notify("La mémoire ROM n'a pas chargé correctement.",ImVec4(1,0,0,1));
			}
			return this->romFile!=NULL;
		}
		
	private:
		std::mutex romMutex;
		FILE* romFile=NULL;
};

class ROMSelector: public ROMLoader{
	public:
		ROMSelector(const char* dir){
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
		}
		~ROMSelector(){
			free((void*)this->searchDir);
			if (this->ROMSelected!=NULL) free((void*)this->ROMSelected);
			std::for_each(this->ROMCandidate.begin(), this->ROMCandidate.end(), [](char* f) { free(f); });
		}
		char* getSelected(){
			return this->ROMSelected;
		}
		
		bool widget(){
			bool s=false;
			bool rom_combo_state;
			if (this->ROMSelected==NULL){
				ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0,0,1));
				rom_combo_state=ImGui::BeginCombo("##rom", "<ROM introuvable>", 0);
				ImGui::PopStyleColor();
			}
			else{
				rom_combo_state=ImGui::BeginCombo("##rom", std::filesystem::path(this->ROMSelected).filename().stem().string().c_str(), 0);
			}
			
			if (rom_combo_state!=this->rom_combo_state_previous){
				if(rom_combo_state) this->updateFileList();
				
				this->rom_combo_state_previous=rom_combo_state;
			}
			
			if(rom_combo_state){
				std::for_each(this->ROMCandidate.begin(), this->ROMCandidate.end(), [this,&s](char* f) {
					if (ImGui::Selectable(std::filesystem::path(f).filename().stem().string().c_str())){
						this->Select(f);
						s=true;
					}
				});
				ImGui::EndCombo();
			}
			
			ImGui::TextLinkOpenURL("Ouvrir le dossier##rom",std::filesystem::absolute(this->searchDir).string().c_str());
			return s;
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"ROM file");
			if (cJSON_IsString(c_param)){
				this->Select(c_param->valuestring);
			}
		}
		void exportConfig(cJSON* config){
			cJSON_AddStringToObject(config,"ROM file",(this->ROMSelected==NULL)?"":this->ROMSelected);
		}
	private:
		char* searchDir;
		
		static constexpr const char* ext[6]={".rom",".bin",".erom",".dmp",".dump",""};
		static constexpr size_t file_size=0x40000;
		
		char* ROMSelected=NULL;
		std::vector<char*> ROMCandidate;
		
		bool rom_combo_state_previous=false;
		
		void Select(const char* f){
			if (this->isCandidate(f)){
				if (this->ROMSelected!=NULL) free(this->ROMSelected);
				this->ROMSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->ROMSelected,f);
				//callback
				this->loadROMFile(this->ROMSelected);
			}
		}
		
		bool isCandidate(const char* f){
			if (!std::filesystem::is_regular_file(f)) return false;
			
			if (std::filesystem::file_size(f)>this->file_size) return false;
			
			for (long long unsigned int i=0;i<sizeof(this->ext)/sizeof(this->ext[0]);i++){
				if (strcmp(this->ext[i],std::filesystem::path(f).extension().string().c_str())==0) return true;
			}
			return false;
		}
		void updateFileList(){
			std::for_each(this->ROMCandidate.begin(), this->ROMCandidate.end(), [](char* f) { free(f); });
			this->ROMCandidate.clear();
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			for (const auto& entry : std::filesystem::directory_iterator(this->searchDir)) {
				if ((this->ROMSelected==NULL||!std::filesystem::equivalent(entry.path(),this->ROMSelected))&&this->isCandidate(entry.path().string().c_str())){
					size_t s=strlen(entry.path().string().c_str());
					char* f=(char*)malloc(s+1);
					strcpy(f,std::filesystem::path(entry.path()).make_preferred().string().c_str());
					this->ROMCandidate.push_back(f);
				}
			}
		}
};
#endif
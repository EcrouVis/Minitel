#ifndef RAM_SELECTOR_H
#define RAM_SELECTOR_H
#include <mutex>
#include <cstring>
#include <cstdio>
#include "circuit/MemoryManagerInterface.h"
#include "io/NotificationServer.h"
#include "circuit/SRAM_64k.h"
#include "cJSON/cJSON.h"
class RAMManager:public MemoryManager{
	public:
		~RAMManager(){
			std::lock_guard<std::mutex> lock(this->ramMutex);
			if (this->ramFile!=NULL) fclose(this->ramFile);
			this->ramFile=NULL;
		}
		void loadMemory(unsigned char* m) override final{
			memset(m,0x00,ERAM_SIZE);
			{
				std::lock_guard<std::mutex> lock(this->ramMutex);
				if (this->ramFile!=NULL){
					fseek(this->ramFile,0,SEEK_SET);
					fread(m,sizeof(unsigned char),ERAM_SIZE,this->ramFile);
				}
			}
		}
		void saveMemory(unsigned char* m) override final{
			std::lock_guard<std::mutex> lock(this->ramMutex);
			if (this->ramFile!=NULL){
				fseek(this->ramFile,0,SEEK_SET);
				fwrite(m,sizeof(unsigned char),ERAM_SIZE,this->ramFile);
			}
		}
	protected:
		bool loadRAMFile(const char* r){
			std::lock_guard<std::mutex> lock(this->ramMutex);
			if (this->ramFile!=NULL) fclose(this->ramFile);
			this->ramFile=NULL;
			if (r!=NULL){
				this->ramFile=fopen(r,"rb+");
				if (this->ramFile==NULL){
					getNotificationServer()->notify("La mémoire RAM n'a pas chargé correctement.",ImVec4(1,0,0,1));
				}
			}
			return this->ramFile!=NULL;
		}
	private:
		std::mutex ramMutex;
		FILE* ramFile=NULL;
};

class RAMSelector: public RAMManager{
	public:
		RAMSelector(const char* dir){
			this->setDir(dir);
		}
		~RAMSelector(){
			if (this->searchDir!=NULL) free((void*)this->searchDir);
			if (this->RAMSelected!=NULL) free((void*)this->RAMSelected);
			std::for_each(this->RAMCandidate.begin(), this->RAMCandidate.end(), [](char* f) { free(f); });
		}
		void setDir(const char* dir){
			if (this->searchDir!=NULL) free(this->searchDir);
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			this->Select(NULL);
		}
		
		void widget(){
			bool ram_combo_state;
			if (this->RAMSelected==NULL){
				ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0.5,0,1));
				ram_combo_state=ImGui::BeginCombo("##ram", "<Invité>", 0);
				ImGui::PopStyleColor();
			}
			else{
				ram_combo_state=ImGui::BeginCombo("##ram", std::filesystem::path(this->RAMSelected).filename().stem().string().c_str(), 0);
			}
			
			if (ram_combo_state!=this->ram_combo_state_previous){
				if(ram_combo_state) this->updateFileList();
				
				this->ram_combo_state_previous=ram_combo_state;
			}
			
			if(ram_combo_state){
				if (this->RAMSelected!=NULL){
					ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0.5,0,1));
					if (ImGui::Selectable("<Invité>")) this->Select(NULL);
					ImGui::PopStyleColor();
				}
				
				std::for_each(this->RAMCandidate.begin(), this->RAMCandidate.end(), [this](char* f) {
					if (ImGui::Selectable(std::filesystem::path(f).filename().stem().string().c_str())){
						this->Select(f);
					}
				});
				ImGui::EndCombo();
			}
			ImGui::SameLine();
			if (ImGui::Button(this->new_profile?"-":"+")){
				this->new_profile=!this->new_profile;
				this->new_profile_name[0] = 0;
				this->disallow_new_profile=true;
			}
			
			ImGui::SameLine();
			bool no_profile=(this->RAMSelected==NULL);
			if (no_profile) ImGui::BeginDisabled();
			if (ImGui::Button("Supprimer")) {
				this->deleteSelectedFile();
			}
			if (no_profile) ImGui::EndDisabled();
			
			if (this->new_profile){
				if(ImGui::InputTextWithHint("##input_profile","Nouveau profil", this->new_profile_name, IM_ARRAYSIZE(this->new_profile_name),ImGuiInputTextFlags_CallbackCharFilter,this->FilterReservedLetters)){
					this->disallow_new_profile=this->profileFileExist(this->new_profile_name)||(strlen(this->new_profile_name)<4);
				}
				ImGui::SameLine();
				
				if (this->disallow_new_profile) ImGui::BeginDisabled();
				if(ImGui::Button("Créer")){
					addProfile(this->new_profile_name);
					
					this->new_profile_name[0] = 0;
					this->new_profile=false;
				}
				if (this->disallow_new_profile) ImGui::EndDisabled();
			}
			
			if (this->searchDir!=NULL){
				ImGui::TextLinkOpenURL("Ouvrir le dossier##ram",std::filesystem::absolute(this->searchDir).string().c_str());
			}
		}
		
		const char* getSelected(){
			return this->RAMSelected;
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"RAM file");
			if (cJSON_IsString(c_param)&&strcmp(c_param->valuestring,"")!=0){
				this->Select(c_param->valuestring);
			}
			else{
				this->Select(NULL);
			}
		}
		void exportConfig(cJSON* config){
			cJSON_AddStringToObject(config,"RAM file",(this->RAMSelected==NULL)?"":this->RAMSelected);
		}
		
	private:
		char* searchDir=NULL;
		
		static constexpr const char* ext[4]={".raw",".bin",".ram",".eram"};
		static constexpr  size_t file_size=0x10000;
		
		char* RAMSelected=NULL;
		std::vector<char*> RAMCandidate;
		
		bool ram_combo_state_previous=false;
		bool new_profile=false;
		char new_profile_name[32]="";
		bool disallow_new_profile=true;
		
		void Select(const char* f){
			if (f==NULL){
				if (this->RAMSelected!=NULL) free(this->RAMSelected);
				this->RAMSelected=NULL;
				//callback
				this->loadRAMFile(this->RAMSelected);
			}
			else if (this->isCandidate(f)){
				if (this->RAMSelected!=NULL) free(this->RAMSelected);
				this->RAMSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->RAMSelected,f);
				//callback
				this->loadRAMFile(this->RAMSelected);
			}
		}
		
		bool isCandidate(const char* f){
			if (!std::filesystem::is_regular_file(f)) return false;
			
			if (std::filesystem::file_size(f)!=this->file_size) return false;
			
			for (long long unsigned int i=0;i<sizeof(this->ext)/sizeof(this->ext[0]);i++){
				if (strcmp(this->ext[i],std::filesystem::path(f).extension().string().c_str())==0) return true;
			}
			return false;
		}
		void updateFileList(){
			std::for_each(this->RAMCandidate.begin(), this->RAMCandidate.end(), [](char* f) { free(f); });
			this->RAMCandidate.clear();
			
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			for (const auto& entry : std::filesystem::directory_iterator(this->searchDir)) {
				if ((this->RAMSelected==NULL||!std::filesystem::equivalent(entry,this->RAMSelected))&&this->isCandidate(entry.path().string().c_str())){
					
					size_t s=strlen(entry.path().string().c_str());
					char* f=(char*)malloc(s+1);
					strcpy(f,std::filesystem::path(entry.path()).make_preferred().string().c_str());
					
					this->RAMCandidate.push_back(f);
				}
			}
		}
		void deleteSelectedFile(){
			char* f=this->RAMSelected;
			this->RAMSelected=NULL;
			//callback
			this->loadRAMFile(this->RAMSelected);
			std::filesystem::remove(f);
			free(f);
		}
		void addProfile(const char* profile){
			std::filesystem::path p=this->searchDir;
			p/=profile;
			p+=this->ext[0];
			char* fpath=(char*)malloc(strlen(p.string().c_str())+1);
			strcpy(fpath,p.string().c_str());
			
			std::ofstream ofs(fpath,std::ios::binary|std::ios::out);
			ofs.seekp(ERAM_SIZE-1);
			ofs.write("",1);
			ofs.close();
			
			if (this->RAMSelected!=NULL) free(this->RAMSelected);
			this->RAMSelected=fpath;
			//callback
			this->loadRAMFile(this->RAMSelected);
		}
		bool profileFileExist(const char* profile){
			std::filesystem::path p=this->searchDir;
			p/=profile;
			p+=this->ext[0];
			bool e=std::filesystem::exists(p);
			return e;
		}
		static int FilterReservedLetters(ImGuiInputTextCallbackData* data){
			if (data->EventChar < 256 && data->EventChar > 31 && !strchr("/\\\"<>:|?*.", (char)data->EventChar)) return 0;
			return 1;
		}
};
#endif
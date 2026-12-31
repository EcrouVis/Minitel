#ifndef CHARSET_SELECTOR_H
#define CHARSET_SELECTOR_H
#include <mutex>
#include <cstring>
#include "circuit/MemoryManagerInterface.h"
#include "io/NotificationServer.h"
#include "circuit/TS9347.h"
#include "cJSON/cJSON.h"
class CharsetLoader: public MemoryManager{
	public:
		void loadMemory(unsigned char* m) override final{
			std::lock_guard<std::mutex> lock(this->arrayMutex);
			memcpy(m,this->charsetCopy,ROM_CHARSET_SIZE);
		}
		
	protected:
		bool loadCharsetFile(const char* cs){
			bool s=true;
			if (cs==NULL||strlen(cs)==0||!std::filesystem::is_regular_file(cs)){
				getNotificationServer()->notify("La texture pour l'affichage vidéo est manquante.",ImVec4(1,0,0,1));
				s=false;
			}
			else{
				int width, height, nrChannels;
				unsigned char *data = stbi_load(cs, &width, &height, &nrChannels, 1);
				//free(path);
				if (data==NULL){
					getNotificationServer()->notify("La texture pour l'affichage vidéo n'a pas chargé correctement.",ImVec4(1,0,0,1));
					s=false;
				}
				else{
					int nW=width/8;
					int nH=height/10;
					int n=288;
					if ((nW*nH)<n) n=nW*nH;
					
					{
						std::lock_guard<std::mutex> lock(this->arrayMutex);
						
						if (nH>nW){
							for (int i=0;i<n;i++){//char i
								int j=(i%nH)*10*width+(i/nH)*8;//char 0,0 position
								for (int s=0;s<10;s++){//slice
									unsigned char sd=0;
									for (int k=0;k<8;k++){//pixel in slice
										sd=(sd>>1)|((data[j+s*width+k]==0)?0:0x80);
									}
									this->charsetCopy[i*10+s]=sd;
								}
							}
						}
						else{
							for (int i=0;i<n;i++){//char i
								int j=(i%nW)*8+(i/nW)*10*width;//char 0,0 position
								for (int s=0;s<10;s++){//slice
									unsigned char sd=0;
									for (int k=0;k<8;k++){//pixel in slice
										sd=(sd>>1)|((data[j+s*width+k]==0)?0:0x80);
									}
									this->charsetCopy[i*10+s]=sd;
								}
							}
						}
					}
					stbi_image_free(data);
				}
			}
			return s;
		}
		
	private:
		std::mutex arrayMutex;
		unsigned char charsetCopy[ROM_CHARSET_SIZE]={0};
};

class CharsetSelector: public CharsetLoader{
	public:
		CharsetSelector(const char* dir){
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
		}
		~CharsetSelector(){
			free((void*)this->searchDir);
			if (this->CharsetSelected!=NULL) free((void*)this->CharsetSelected);
			std::for_each(this->CharsetCandidate.begin(), this->CharsetCandidate.end(), [](char* f) { free(f); });
		}
		
		bool widget(){
			bool s=false;
			bool charset_combo_state;
			if (this->CharsetSelected==NULL){
				ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0,0,1));
				charset_combo_state=ImGui::BeginCombo("##charset", "<Jeu de caractères introuvable>", 0);
				ImGui::PopStyleColor();
			}
			else{
				charset_combo_state=ImGui::BeginCombo("##charset", std::filesystem::path(this->CharsetSelected).filename().stem().string().c_str(), 0);
			}
			
			if (charset_combo_state!=this->charset_combo_state_previous){
				if(charset_combo_state) this->updateFileList();
				
				this->charset_combo_state_previous=charset_combo_state;
			}
			
			if(charset_combo_state){
				std::for_each(this->CharsetCandidate.begin(), this->CharsetCandidate.end(), [this,&s](char* f) {
					if (ImGui::Selectable(std::filesystem::path(f).filename().stem().string().c_str())){
						this->Select(f);
						s=true;
					}
				});
				ImGui::EndCombo();
			}
			
			ImGui::TextLinkOpenURL("Ouvrir le dossier##charset",std::filesystem::absolute(this->searchDir).string().c_str());
			
			if (this->CharsetSelected!=NULL&&!this->loadingState){
				ImGui::TextColored(ImVec4(1, 0, 0, 1), "La texture pour l'affichage vidéo n'a pas chargé correctement.");
				ImGui::TextColored(ImVec4(1, 0, 0, 1), "Veuillez vérifier que \"%s\" existe ou n'est pas corrompu.", this->CharsetSelected);
			}
			
			return s;
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"Character set file");
			if (cJSON_IsString(c_param)){
				this->Select(c_param->valuestring);
			}
		}
		
		void exportConfig(cJSON* config){
			cJSON_AddStringToObject(config,"Character set file",(this->CharsetSelected==NULL)?"":this->CharsetSelected);
		}
		
	private:
		char* searchDir;
		
		static constexpr const char* ext[5]={".png",".jpg",".bmp",".jpeg",".gif"};
		
		char* CharsetSelected=NULL;
		std::vector<char*> CharsetCandidate;
		
		bool charset_combo_state_previous=false;
		
		bool loadingState=true;
		
		void Select(const char* f){
			if (this->isCandidate(f)){
				if (this->CharsetSelected!=NULL) free(this->CharsetSelected);
				this->CharsetSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->CharsetSelected,f);
				this->loadingState=this->loadCharsetFile(this->CharsetSelected);
			}
		}
		
		bool isCandidate(const char* f){
			if (!std::filesystem::is_regular_file(f)) return false;
			
			for (long long unsigned int i=0;i<sizeof(this->ext)/sizeof(this->ext[0]);i++){
				if (strcmp(this->ext[i],std::filesystem::path(f).extension().string().c_str())==0) return true;
			}
			return false;
		}
		void updateFileList(){
			std::for_each(this->CharsetCandidate.begin(), this->CharsetCandidate.end(), [](char* f) { free(f); });
			this->CharsetCandidate.clear();
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			for (const auto& entry : std::filesystem::directory_iterator(this->searchDir)) {
				if ((this->CharsetSelected==NULL||!std::filesystem::equivalent(entry.path(),this->CharsetSelected))&&this->isCandidate(entry.path().string().c_str())){
					size_t s=strlen(entry.path().string().c_str());
					char* f=(char*)malloc(s+1);
					strcpy(f,std::filesystem::path(entry.path()).make_preferred().string().c_str());
					this->CharsetCandidate.push_back(f);
				}
			}
		}
};
#endif
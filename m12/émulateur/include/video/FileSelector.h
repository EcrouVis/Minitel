#ifndef FILESELECTOR_H
#define FILESELECTOR_H
#include <filesystem>
#include <vector>
#include <algorithm>
#include <functional>
#include <fstream>
//bug/limitations with directory_iterator for long path on windows ??? (ex: max out length directory containing M12.exe -> instead of finding ./ressources/*.bmp, it finds ./ressources/M12.exe ...)
class ThemeSelector{
	public:
		ThemeSelector(const char* dir){
			this->setDir(dir);
		}
		~ThemeSelector(){
			if (this->searchDir!=NULL) free((void*)this->searchDir);
			if (this->FileSelected!=NULL) free((void*)this->FileSelected);
			std::for_each(this->FileCandidate.begin(), this->FileCandidate.end(), [](char* f) { free(f); });
			if (this->NiceNameMem!=NULL) free(this->NiceNameMem);
		}
		void setDir(const char* dir){
			if (this->searchDir!=NULL) free(this->searchDir);
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			this->Select(NULL);
		}
		void Select(const char* f){
			if (f!=NULL&&this->isCandidate(f)){
				if (this->FileSelected!=NULL) free(this->FileSelected);
				this->FileSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->FileSelected,f);
				this->FileSelected[strlen(f)]=0;
				//callback
				this->selectionCallback(this->FileSelected);
			}
		}
		char* getSelected(){
			return this->FileSelected;
		}
		
		void widget(){
			bool combo_state;
			if (this->FileSelected==NULL){
				ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0,0,1));
				combo_state=ImGui::BeginCombo("##theme", "", 0);
				ImGui::PopStyleColor();
			}
			else{
				combo_state=ImGui::BeginCombo("##theme", this->NiceName(this->FileSelected), 0);
			}
			
			if (combo_state!=this->combo_state_previous){
				if(combo_state) this->updateFileList();
				
				this->combo_state_previous=combo_state;
			}
			
			if(combo_state){
				for (const char* b: this->Builtin){
					if (ImGui::Selectable(this->NiceName(b))) this->Select(b);
				}
				std::for_each(this->FileCandidate.begin(), this->FileCandidate.end(), [this](char* f) {
					if (ImGui::Selectable(this->NiceName(f))){
						this->Select(f);
					}
				});
				ImGui::EndCombo();
			}
			
			if (this->searchDir!=NULL){
				ImGui::TextLinkOpenURL("Ouvrir le dossier##theme",std::filesystem::absolute(this->searchDir).string().c_str());
			}
		}
		
		void setCallback(std::function<void(char*)> func){
			this->selectionCallback=func;
		}
		
		static constexpr char Builtin[3][2]={"0","1","2"};
	private:
		char* searchDir=NULL;
		
		char* FileSelected=NULL;
		std::vector<char*> FileCandidate;
		
		bool combo_state_previous=false;
		
		std::function<void(char*)> selectionCallback=[](char* f){};
		
		char* NiceNameMem=NULL;
		
		bool isCandidate(const char* f){
			for (const char* b: this->Builtin){
				if (strcmp(f,b)==0) return true;
			}
			if (!std::filesystem::is_regular_file(f)) return false;
			return strcmp(".json",std::filesystem::path(f).extension().string().c_str())==0;
		}
		void updateFileList(){
			std::for_each(this->FileCandidate.begin(), this->FileCandidate.end(), [](char* f) { free(f); });
			this->FileCandidate.clear();
			
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			for (const auto& entry : std::filesystem::directory_iterator(this->searchDir)) {
				if (this->isCandidate(entry.path().string().c_str())){
					size_t s=strlen(entry.path().string().c_str());
					char* f=(char*)malloc(s+1);
					strcpy(f,std::filesystem::path(entry.path()).make_preferred().string().c_str());
					f[s]=0;
					this->FileCandidate.push_back(f);
				}
			}
		}
		const char* NiceName(const char* f){
			if (strcmp(f,this->Builtin[0])==0) return "ImGui Sombre (intégré)";
			if (strcmp(f,this->Builtin[1])==0) return "ImGui Clair (intégré)";
			if (strcmp(f,this->Builtin[2])==0) return "ImGui Classique (intégré)";
			std::string nns=std::filesystem::path(f).filename().stem().string();
			const char* nn=nns.c_str();
			if (this->NiceNameMem==NULL||strlen(this->NiceNameMem)<strlen(nn)){
				if (this->NiceNameMem!=NULL) free(this->NiceNameMem);
				this->NiceNameMem=(char*)malloc((strlen(nn)+1)*sizeof(char));
			}
			strcpy(this->NiceNameMem,nn);
			return this->NiceNameMem;
		}
};
class ThemeNameInput{
	public:
		ThemeNameInput(const char* dir){
			this->setDir(dir);
		}
		~ThemeNameInput(){
			if (this->outputDir!=NULL) free((void*)this->outputDir);
		}
		void setDir(const char* dir){
			if (this->outputDir!=NULL) free(this->outputDir);
			this->outputDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->outputDir,dir);
			if (!std::filesystem::is_directory(this->outputDir)) std::filesystem::create_directories(this->outputDir);
		}
		void setCallback(std::function<void(const char*)> func){
			this->filenameCallback=func;
		}
		void widget(){
			if(ImGui::InputTextWithHint("##input_theme","Nouveau thème", this->theme_name, IM_ARRAYSIZE(this->theme_name),ImGuiInputTextFlags_CallbackCharFilter,this->FilterReservedLetters)){
				this->disallow_name=this->themeFileExist(this->theme_name)||(strlen(this->theme_name)<4);
			}
			ImGui::SameLine();
			
			if (this->disallow_name) ImGui::BeginDisabled();
			if(ImGui::Button("Créer")){
				std::filesystem::path p=this->outputDir;
				p/=this->theme_name;
				p+=this->ext;
				this->filenameCallback(p.string().c_str());
				
				this->theme_name[0] = 0;
			}
			if (this->disallow_name) ImGui::EndDisabled();
		}
	private:
		bool disallow_name=true;
		char theme_name[32]="";
		static constexpr char ext[]=".json";
		std::function<void(const char*)> filenameCallback=[](const char* f){};
		char* outputDir=NULL;
		
		bool themeFileExist(const char* name){
			std::filesystem::path p=this->outputDir;
			p/=name;
			p+=this->ext;
			return std::filesystem::exists(p);
		}
		static int FilterReservedLetters(ImGuiInputTextCallbackData* data){
			if (data->EventChar < 256 && data->EventChar > 31 && !strchr("/\\\"<>:|?*.", (char)data->EventChar)) return 0;
			return 1;
		}
};
class TranslationTableSelector{
	public:
		TranslationTableSelector(const char* dir){
			this->setDir(dir);
		}
		~TranslationTableSelector(){
			if (this->searchDir!=NULL) free((void*)this->searchDir);
			if (this->FileSelected!=NULL) free((void*)this->FileSelected);
			std::for_each(this->FileCandidate.begin(), this->FileCandidate.end(), [](char* f) { free(f); });
			if (this->NiceNameMem!=NULL) free(this->NiceNameMem);
		}
		void setDir(const char* dir){
			if (this->searchDir!=NULL) free(this->searchDir);
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			this->Select(NULL);
		}
		void Select(const char* f){
			if (f!=NULL&&this->isCandidate(f)){
				if (this->FileSelected!=NULL) free(this->FileSelected);
				this->FileSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->FileSelected,f);
				this->FileSelected[strlen(f)]=0;
				//callback
				this->selectionCallback(this->FileSelected);
			}
		}
		char* getSelected(){
			return this->FileSelected;
		}
		
		void widget(){
			bool combo_state;
			if (this->FileSelected==NULL){
				ImGui::PushStyleColor(ImGuiCol_Text,ImVec4(1,0,0,1));
				combo_state=ImGui::BeginCombo("##translation_table", "", 0);
				ImGui::PopStyleColor();
			}
			else{
				combo_state=ImGui::BeginCombo("##translation_table", this->NiceName(this->FileSelected), 0);
			}
			
			if (combo_state!=this->combo_state_previous){
				if(combo_state) this->updateFileList();
				
				this->combo_state_previous=combo_state;
			}
			
			if(combo_state){
				for (const char* b: this->Builtin){
					if (ImGui::Selectable(this->NiceName(b))) this->Select(b);
				}
				std::for_each(this->FileCandidate.begin(), this->FileCandidate.end(), [this](char* f) {
					if (ImGui::Selectable(this->NiceName(f))){
						this->Select(f);
					}
				});
				ImGui::EndCombo();
			}
			
			if (this->searchDir!=NULL){
				ImGui::TextLinkOpenURL("Ouvrir le dossier##translation_table",std::filesystem::absolute(this->searchDir).string().c_str());
			}
		}
		
		void setCallback(std::function<void(char*)> func){
			this->selectionCallback=func;
		}
		
		static constexpr char Builtin[1][2]={"0"};
	private:
		char* searchDir=NULL;
		
		char* FileSelected=NULL;
		std::vector<char*> FileCandidate;
		
		bool combo_state_previous=false;
		
		std::function<void(char*)> selectionCallback=[](char* f){};
		
		char* NiceNameMem=NULL;
		
		bool isCandidate(const char* f){
			for (const char* b: this->Builtin){
				if (strcmp(f,b)==0) return true;
			}
			if (!std::filesystem::is_regular_file(f)) return false;
			return strcmp(".json",std::filesystem::path(f).extension().string().c_str())==0;
		}
		void updateFileList(){
			std::for_each(this->FileCandidate.begin(), this->FileCandidate.end(), [](char* f) { free(f); });
			this->FileCandidate.clear();
			
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			for (const auto& entry : std::filesystem::directory_iterator(this->searchDir)) {
				if (this->isCandidate(entry.path().string().c_str())){
					size_t s=strlen(entry.path().string().c_str());
					char* f=(char*)malloc(s+1);
					strcpy(f,std::filesystem::path(entry.path()).make_preferred().string().c_str());
					f[s]=0;
					this->FileCandidate.push_back(f);
				}
			}
		}
		const char* NiceName(const char* f){
			if (strcmp(f,this->Builtin[0])==0) return "AZERTY (intégré)";
			std::string nns=std::filesystem::path(f).filename().stem().string();
			const char* nn=nns.c_str();
			if (this->NiceNameMem==NULL||strlen(this->NiceNameMem)<strlen(nn)){
				if (this->NiceNameMem!=NULL) free(this->NiceNameMem);
				this->NiceNameMem=(char*)malloc((strlen(nn)+1)*sizeof(char));
			}
			strcpy(this->NiceNameMem,nn);
			return this->NiceNameMem;
		}
};
class TranslationTableNameInput{
	public:
		TranslationTableNameInput(const char* dir){
			this->setDir(dir);
		}
		~TranslationTableNameInput(){
			if (this->outputDir!=NULL) free((void*)this->outputDir);
		}
		void setDir(const char* dir){
			if (this->outputDir!=NULL) free(this->outputDir);
			this->outputDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->outputDir,dir);
			if (!std::filesystem::is_directory(this->outputDir)) std::filesystem::create_directories(this->outputDir);
		}
		void setCallback(std::function<void(const char*)> func){
			this->filenameCallback=func;
		}
		void widget(){
			if(ImGui::InputTextWithHint("##input_translation_table","Nouvelle table", this->filename, IM_ARRAYSIZE(this->filename),ImGuiInputTextFlags_CallbackCharFilter,this->FilterReservedLetters)){
				this->disallow_name=this->fileExist(this->filename)||(strlen(this->filename)<4);
			}
			ImGui::SameLine();
			
			if (this->disallow_name) ImGui::BeginDisabled();
			if(ImGui::Button("Créer")){
				std::filesystem::path p=this->outputDir;
				p/=this->filename;
				p+=this->ext;
				this->filenameCallback(p.string().c_str());
				
				this->filename[0] = 0;
			}
			if (this->disallow_name) ImGui::EndDisabled();
		}
	private:
		bool disallow_name=true;
		char filename[32]="";
		static constexpr char ext[]=".json";
		std::function<void(const char*)> filenameCallback=[](const char* f){};
		char* outputDir=NULL;
		
		bool fileExist(const char* name){
			std::filesystem::path p=this->outputDir;
			p/=name;
			p+=this->ext;
			return std::filesystem::exists(p);
		}
		static int FilterReservedLetters(ImGuiInputTextCallbackData* data){
			if (data->EventChar < 256 && data->EventChar > 31 && !strchr("/\\\"<>:|?*.", (char)data->EventChar)) return 0;
			return 1;
		}
};
#endif
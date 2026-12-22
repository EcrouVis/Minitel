#ifndef FILESELECTOR_H
#define FILESELECTOR_H
#include <filesystem>
#include <vector>
#include <algorithm>
#include <functional>
#include <fstream>
//bug/limitations with directory_iterator for long path on windows ??? (ex: max out length directory containing M12.exe -> instead of finding ./ressources/*.bmp, it finds ./ressources/M12.exe ...)
class ROMSelector{
	public:
		ROMSelector(const char* dir){
			this->setDir(dir);
		}
		~ROMSelector(){
			if (this->searchDir!=NULL) free((void*)this->searchDir);
			if (this->ROMSelected!=NULL) free((void*)this->ROMSelected);
			std::for_each(this->ROMCandidate.begin(), this->ROMCandidate.end(), [](char* f) { free(f); });
		}
		void setDir(const char* dir){
			if (this->searchDir!=NULL) free(this->searchDir);
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			this->Select(NULL);
		}
		void Select(const char* f){
			if (f==NULL){
				if (this->ROMSelected!=NULL) free(this->ROMSelected);
				this->ROMSelected=NULL;
				//callback
				this->selectionCallback(this->ROMSelected);
			}
			else if (this->isCandidate(f)){
				if (this->ROMSelected!=NULL) free(this->ROMSelected);
				this->ROMSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->ROMSelected,f);
				this->ROMSelected[strlen(f)]=0;
				//callback
				this->selectionCallback(this->ROMSelected);
			}
		}
		char* getSelected(){
			return this->ROMSelected;
		}
		
		void widget(){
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
				std::for_each(this->ROMCandidate.begin(), this->ROMCandidate.end(), [this](char* f) {
					if (ImGui::Selectable(std::filesystem::path(f).filename().stem().string().c_str())){
						this->Select(f);
					}
				});
				ImGui::EndCombo();
			}
			
			if (this->searchDir!=NULL){
				ImGui::TextLinkOpenURL("Ouvrir le dossier##rom",std::filesystem::absolute(this->searchDir).string().c_str());
			}
		}
		
		void setCallback(std::function<void(char*)> func){
			this->selectionCallback=func;
		}
		
	private:
		char* searchDir=NULL;
		
		static constexpr const char* ext[6]={".rom",".bin",".erom",".dmp",".dump",""};
		static constexpr size_t file_size=0x40000;
		
		char* ROMSelected=NULL;
		std::vector<char*> ROMCandidate;
		
		bool rom_combo_state_previous=false;
		
		std::function<void(char*)> selectionCallback=[](char* f){};
		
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
					f[s]=0;
					this->ROMCandidate.push_back(f);
				}
			}
		}
};
class RAMSelector{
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
		void Select(const char* f){
			if (f==NULL){
				if (this->RAMSelected!=NULL) free(this->RAMSelected);
				this->RAMSelected=NULL;
				//callback
				this->selectionCallback(this->RAMSelected);
			}
			else if (this->isCandidate(f)){
				if (this->RAMSelected!=NULL) free(this->RAMSelected);
				this->RAMSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->RAMSelected,f);
				this->RAMSelected[strlen(f)]=0;
				//callback
				this->selectionCallback(this->RAMSelected);
			}
		}
		char* getSelected(){
			return this->RAMSelected;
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
		
		void setCallback(std::function<void(char*)> func){
			this->selectionCallback=func;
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
		
		std::function<void(char*)> selectionCallback=[](char* f){};
		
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
					f[s]=0;
					
					this->RAMCandidate.push_back(f);
				}
			}
		}
		void deleteSelectedFile(){
			char* f=this->RAMSelected;
			this->RAMSelected=NULL;
			//callback
			this->selectionCallback(this->RAMSelected);
			std::filesystem::remove(f);
			free(f);
		}
		void addProfile(const char* profile){
			/*size_t fpath_size=strlen(profile)+strlen(this->searchDir)+strlen(this->ext[0])+1;
			char* fpath=(char*)malloc(fpath_size);
			std::fill_n(fpath,fpath_size,0);
			strcpy(fpath,this->searchDir);
			strcat(fpath,profile);
			strcat(fpath,this->ext[0]);*/
			std::filesystem::path p=this->searchDir;
			p/=profile;
			p+=this->ext[0];
			char* fpath=(char*)malloc(strlen(p.string().c_str())+1);
			strcpy(fpath,p.string().c_str());
			fpath[strlen(p.string().c_str())]=0;
			
			std::ofstream ofs(fpath,std::ios::binary|std::ios::out);
			ofs.seekp(ERAM_SIZE-1);
			ofs.write("",1);
			ofs.close();
			
			if (this->RAMSelected!=NULL) free(this->RAMSelected);
			this->RAMSelected=fpath;
			//callback
			this->selectionCallback(this->RAMSelected);
		}
		bool profileFileExist(const char* profile){
			size_t fpath_size=strlen(profile)+strlen(this->searchDir)+strlen(this->ext[0])+1;
			char* fpath=(char*)malloc(fpath_size);
			std::fill_n(fpath,fpath_size,0);
			strcpy(fpath,this->searchDir);
			strcat(fpath,profile);
			strcat(fpath,this->ext[0]);
			bool e=std::filesystem::exists(std::filesystem::path(fpath));
			free((void*)fpath);
			return e;
		}
		static int FilterReservedLetters(ImGuiInputTextCallbackData* data){
			if (data->EventChar < 256 && data->EventChar > 31 && !strchr("/\\\"<>:|?*.", (char)data->EventChar)) return 0;
			return 1;
		}
};
class CharsetSelector{
	public:
		CharsetSelector(const char* dir){
			this->setDir(dir);
		}
		~CharsetSelector(){
			if (this->searchDir!=NULL) free((void*)this->searchDir);
			if (this->CharsetSelected!=NULL) free((void*)this->CharsetSelected);
			std::for_each(this->CharsetCandidate.begin(), this->CharsetCandidate.end(), [](char* f) { free(f); });
		}
		void setDir(const char* dir){
			if (this->searchDir!=NULL) free(this->searchDir);
			this->searchDir=(char*)malloc(strlen(dir)+1);
			strcpy(this->searchDir,dir);
			if (!std::filesystem::is_directory(this->searchDir)) std::filesystem::create_directories(this->searchDir);
			this->Select(NULL);
		}
		void Select(const char* f){
			if (f==NULL){
				if (this->CharsetSelected!=NULL) free(this->CharsetSelected);
				this->CharsetSelected=NULL;
				//callback
				this->selectionCallback(this->CharsetSelected);
			}
			else if (this->isCandidate(f)){
				if (this->CharsetSelected!=NULL) free(this->CharsetSelected);
				this->CharsetSelected=(char*)malloc(strlen(f)+1);
				strcpy(this->CharsetSelected,f);
				this->CharsetSelected[strlen(f)]=0;
				//callback
				this->selectionCallback(this->CharsetSelected);
			}
		}
		char* getSelected(){
			return this->CharsetSelected;
		}
		
		void widget(){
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
				std::for_each(this->CharsetCandidate.begin(), this->CharsetCandidate.end(), [this](char* f) {
					if (ImGui::Selectable(std::filesystem::path(f).filename().stem().string().c_str())){
						this->Select(f);
					}
				});
				ImGui::EndCombo();
			}
			
			if (this->searchDir!=NULL){
				ImGui::TextLinkOpenURL("Ouvrir le dossier##charset",std::filesystem::absolute(this->searchDir).string().c_str());
			}
		}
		
		void setCallback(std::function<void(char*)> func){
			this->selectionCallback=func;
		}
		
	private:
		char* searchDir=NULL;
		
		static constexpr const char* ext[5]={".png",".jpg",".bmp",".jpeg",".gif"};
		
		char* CharsetSelected=NULL;
		std::vector<char*> CharsetCandidate;
		
		bool charset_combo_state_previous=false;
		
		std::function<void(char*)> selectionCallback=[](char* f){};
		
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
					f[s]=0;
					this->CharsetCandidate.push_back(f);
				}
			}
		}
};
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
			if (f==NULL){
				if (this->FileSelected!=NULL) free(this->FileSelected);
				this->FileSelected=NULL;
				//callback
				this->selectionCallback(this->FileSelected);
			}
			else if (this->isCandidate(f)){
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
			if (f==NULL){
				if (this->FileSelected!=NULL) free(this->FileSelected);
				this->FileSelected=NULL;
				//callback
				this->selectionCallback(this->FileSelected);
			}
			else if (this->isCandidate(f)){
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
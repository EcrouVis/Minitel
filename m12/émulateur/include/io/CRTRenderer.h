#ifndef CRT_RENDERER_H
#define CRT_RENDERER_H
#include "circuit/VideoInterface.h"

#include "glad/glad.h"
#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"
#include "imgui.h"
#include "cJSON/cJSON.h"

#include <cstdio>
#include <cmath>
#include <chrono>
#include <cstring>
#include <atomic>
 
class VideoBuffer: public VideoOutput{
	public:
		unsigned char* VideoChangeIn(unsigned char* v) override final{
			if (memcmp(this->pFrameRead,v,VIDEO_FRAME_SIZE)){
				v=this->pFrameRead.exchange(v,std::memory_order_relaxed);
				this->newFrame.store(true,std::memory_order_release);
				glfwPostEmptyEvent();
			}
			return v;
		}
		void PowerChangeIn(bool b) override final{
			this->power.store(b,std::memory_order_relaxed);
		}
		
		unsigned char* getVideoFrame(unsigned char* v){
			if (this->newFrame.exchange(false,std::memory_order_acquire)){
				v=this->pFrameRead.exchange(v,std::memory_order_relaxed);
			}
			if (!this->power.load(std::memory_order_relaxed)) memset(v,0,VIDEO_FRAME_SIZE*sizeof(unsigned char));
			return v;
		}
	private:
		unsigned char frame[VIDEO_FRAME_SIZE];
		std::atomic<unsigned char*> pFrameRead=frame;
		
		std::atomic_bool power=false;
		std::atomic_bool newFrame=false;
		
};


class CRTRenderer{
	public:
		VideoBuffer videoBuffer=VideoBuffer();
		void Init(){
			glGenVertexArrays(1,&(this->VertexArrayID));
			glBindVertexArray(this->VertexArrayID);
			
			glGenBuffers(1,&(this->VertexBufferID));
			glBindBuffer(GL_ARRAY_BUFFER,this->VertexBufferID);
			
			glBufferData(GL_ARRAY_BUFFER,sizeof(this->VertexBufferData),this->VertexBufferData,GL_STATIC_DRAW);
			
			this->loadShaders();
			
			this->TextureID=glGetUniformLocation(this->ProgramID,"textureSampler");
			glGenTextures(1,&(this->TextureID));
			
			this->ScaleID=glGetUniformLocation(this->ProgramID,"scale");
			
			this->BlackLevelID=glGetUniformLocation(this->ProgramID,"blackLevel");
			
			this->CurvatureID=glGetUniformLocation(this->ProgramID,"curvature");
			
			this->ScanlineID=glGetUniformLocation(this->ProgramID,"scanline");
			
			glClearColor(0,0,0,0);
			
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		}
		void render(GLFWwindow* window){
			glUseProgram(this->ProgramID);
			
			glActiveTexture(GL_TEXTURE0);
			this->updateTexture();
			glUniform1i(this->TextureID,0);
			
			int width, height;
			glfwGetFramebufferSize(window, &width, &height);
			GLfloat scale[2];
			float l2_1=width*this->CRTHeight;
			float l2_2=height*this->CRTWidth*this->Parameters.width_factor;
			if (l2_1<l2_2){
				scale[0]=0.5;
				scale[1]=-0.5*l2_2/l2_1;
			}
			else{
				scale[0]=0.5*l2_1/l2_2;
				scale[1]=-0.5;
			}
			glUniform2fv(this->ScaleID,1,scale);
			
			glUniform1f(this->BlackLevelID,this->Parameters.black_level*0.01);
			
			glUniform1f(this->CurvatureID,this->Parameters.curvature);
			
			glUniform1i(this->ScanlineID,this->Parameters.scanline);
			
			glEnableVertexAttribArray(0);
			glBindBuffer(GL_ARRAY_BUFFER,this->VertexBufferID);
			glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,(void*)0);
			
			glDrawArrays(GL_TRIANGLES,0,6);
			glDisableVertexAttribArray(0);
		}
	protected:
		struct CRTParameters{
			bool rgb;
			float black_level;
			float curvature;
			float decay;
			bool scanline;
			float width_factor;
			bool bilinear_filter;
		};
		static constexpr CRTParameters CRTRetroPreset{false,12.5,0.225,1./3.,true,2./3,false};
		static constexpr CRTParameters CRTModernPreset{true,0.,0.,0.,false,2./3,false};
		CRTParameters Parameters=CRTRetroPreset;
		
		void updateTexture(bool force=false){
			this->videoPtr=this->videoBuffer.getVideoFrame(this->videoPtr);
			glBindTexture(GL_TEXTURE_2D,this->TextureID);
			constexpr unsigned char l[]={0,102,179,204,128,153,230,255};
			if (this->Parameters.rgb){
				for (int i=0;i<(250+2)*(3*40*8+2);i++){
					this->screenTexture[3*i]=this->videoPtr[i>>1];
					if ((bool)(i&1)) this->screenTexture[3*i]&=0x0F;
					else this->screenTexture[3*i]=this->screenTexture[3*i]>>4;
					// 0000 ABGR
					if ((bool)(this->screenTexture[3*i]&0x08)){
						this->screenTexture[3*i+2]=(this->screenTexture[3*i]&0x04)?0xFF:0;
						this->screenTexture[3*i+1]=(this->screenTexture[3*i]&0x02)?0xFF:0;
						this->screenTexture[3*i]=(this->screenTexture[3*i]&0x01)?0xFF:0;
					}
					else{
						this->screenTexture[3*i]=0;
						this->screenTexture[3*i+1]=0;
						this->screenTexture[3*i+2]=0;
					}
				}
			}
			else{
				for (int i=0;i<(250+2)*(3*40*8+2);i++){
					this->screenTexture[3*i]=this->videoPtr[i>>1];
					if ((bool)(i&1)) this->screenTexture[3*i]&=0x0F;
					else this->screenTexture[3*i]=this->screenTexture[3*i]>>4;
					if ((bool)(this->screenTexture[3*i]&0x08)){
						this->screenTexture[3*i]=l[this->screenTexture[3*i]&0x07];
						this->screenTexture[3*i+1]=this->screenTexture[3*i];
						this->screenTexture[3*i+2]=this->screenTexture[3*i];
					}
					else{
						this->screenTexture[3*i]=0;
						this->screenTexture[3*i+1]=0;
						this->screenTexture[3*i+2]=0;
					}
				}
			}
			std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
			float dt=std::chrono::duration_cast<std::chrono::duration<float>>(now-this->lastScreenUpdate).count();
			this->lastScreenUpdate=now;
			
			if (force||memcmp(this->screenTexture,this->screenTextureDisplay,sizeof(this->screenTexture))){
				float alpha;
				if (this->Parameters.decay<1e-14) alpha=0;
				else alpha=std::exp(-3*dt/this->Parameters.decay);
				
				for (unsigned int i=0;i<sizeof(this->screenTexture)/sizeof(this->screenTexture[0]);i++){
					this->screenTextureDisplay[i]=std::max((unsigned char)(((float)this->screenTextureDisplay[i])*alpha),this->screenTexture[i]);
				}
				glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,3*40*8+2,250+2,0, GL_RGB, GL_UNSIGNED_BYTE,this->screenTextureDisplay);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,this->Parameters.bilinear_filter?GL_LINEAR:GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			}
		}
	private:
		GLuint VertexArrayID;
		GLuint VertexBufferID;
		static constexpr GLfloat VertexBufferData[12]={
			-1, -1,
			 1, -1,
			 1,  1,
			 1,  1,
			-1,  1,
			-1, -1,
		};
		
		static constexpr char VS[]="\
#version 330 core\n\
layout(location=0) in vec2 vertexPosition;\n\
out vec2 pos;\n\
void main(){\n\
	gl_Position.xy=vertexPosition;\n\
	gl_Position.zw=vec2(0.,1.);\n\
	pos=vertexPosition;\n\
}\n\
			";
		GLuint VertexShaderID;
		static constexpr char FS[]="\
#version 330 core\n\
in vec2 pos;\n\
out vec4 color;\n\
uniform sampler2D textureSampler;\n\
uniform float blackLevel;\n\
uniform vec2 scale;\n\
uniform float curvature;\n\
uniform bool scanline;\n\
void main(){\n\
	vec2 UV=pos;\n\
	vec2 curve=curvature*UV.yx;\n\
	UV*=2-sqrt(1-curve*curve);\n\
	UV*=scale;\n\
	UV+=vec2(0.5,0.5);\n\
	if (scanline){\n\
		float transition=(tanh(mod(UV.x*962.-0.5,1.)-0.5)+1.)/2.;\n\
		color.rgb=mix(texture(textureSampler,UV-vec2(0.5/962.,0.)).rgb,texture(textureSampler,UV+vec2(0.5/962.,0.)).rgb,transition);\n\
		float line=mod(UV.y*252.,1.);\n\
		line-=line*line;\n\
		line*=4;\n\
		color.rgb=mix(vec3(blackLevel),color.rgb,line);\n\
	}\n\
	else{\n\
		color.rgb=texture(textureSampler,UV).rgb;\n\
	}\n\
	color.rgb=max(color.rgb,vec3(blackLevel));\n\
	color.a=1.;\n\
}\n\
			";
		GLuint FragmentShaderID;
		GLuint ProgramID;
		
		GLuint TextureID;
		GLuint ScaleID;
		GLuint BlackLevelID;
		GLuint CurvatureID;
		GLuint ScanlineID;
		
		static constexpr float CRTWidth=480;
		static constexpr float CRTHeight=250;
		
		unsigned char videoFrame[VIDEO_FRAME_SIZE];
		unsigned char* videoPtr=videoFrame;
		unsigned char screenTexture[(250+2)*(3*40*8+2)*3];
		
		unsigned char screenTextureDisplay[(250+2)*(3*40*8+2)*3];
		std::chrono::steady_clock::time_point lastScreenUpdate = std::chrono::steady_clock::now();
		
		void loadShaders(){
			this->VertexShaderID=glCreateShader(GL_VERTEX_SHADER);
			this->FragmentShaderID=glCreateShader(GL_FRAGMENT_SHADER);
			
			GLint R=GL_FALSE;
			int Ilength=0;
			char* info=NULL;
			
			const char* SA=this->VS;
			glShaderSource(this->VertexShaderID,1,&SA,NULL);
			glCompileShader(this->VertexShaderID);
			glGetShaderiv(this->VertexShaderID, GL_COMPILE_STATUS, &R);
			glGetShaderiv(this->VertexShaderID, GL_INFO_LOG_LENGTH, &Ilength);
			if (Ilength>0){
				info=(char*)malloc(Ilength+1);
				glGetShaderInfoLog(this->VertexShaderID,Ilength,NULL,info);
				printf("Vertex shader: %s\n",info);
				free((void*)info);
				info=NULL;
			}
			
			SA=this->FS;
			glShaderSource(this->FragmentShaderID,1,&SA,NULL);
			glCompileShader(this->FragmentShaderID);
			glGetShaderiv(this->FragmentShaderID, GL_COMPILE_STATUS, &R);
			glGetShaderiv(this->FragmentShaderID, GL_INFO_LOG_LENGTH, &Ilength);
			if (Ilength>0){
				info=(char*)malloc(Ilength+1);
				glGetShaderInfoLog(this->FragmentShaderID,Ilength,NULL,info);
				printf("Fragment shader: %s\n",info);
				free((void*)info);
				info=NULL;
			}
			
			this->ProgramID=glCreateProgram();
			glAttachShader(this->ProgramID,this->VertexShaderID);
			glAttachShader(this->ProgramID,this->FragmentShaderID);
			glLinkProgram(this->ProgramID);
			glGetProgramiv(this->ProgramID, GL_COMPILE_STATUS, &R);
			glGetProgramiv(this->ProgramID, GL_INFO_LOG_LENGTH, &Ilength);
			if (Ilength>0){
				info=(char*)malloc(Ilength+1);
				glGetProgramInfoLog(this->ProgramID,Ilength,NULL,info);
				printf("Program: %s\n",info);
				free((void*)info);
				info=NULL;
			}
			
			glDetachShader(this->ProgramID,this->VertexShaderID);
			glDetachShader(this->ProgramID,this->FragmentShaderID);
			glDeleteShader(this->VertexShaderID);
			glDeleteShader(this->FragmentShaderID);
		}
};

class CRTModule: public CRTRenderer{
	public:
		bool widget(){
			bool active=false;
			if (ImGui::TreeNode("Paramètres d'affichage CRT")){
				ImGui::Text("Préréglages:");
				ImGui::Indent();
				if(ImGui::Button("Original")){
					this->Parameters=this->CRTRetroPreset;
				}
				ImGui::SameLine();
				if(ImGui::Button("Moderne")){
					this->Parameters=this->CRTModernPreset;
				}
				ImGui::Unindent();
				
				ImGui::Text("Facteur d'étirement de l'image:");
				ImGui::Indent();
				ImGui::SliderFloat("##crt_width", &(this->Parameters.width_factor), 0.5, 1.5, "x%.3f");
				active=active||ImGui::IsItemActive();
				ImGui::SameLine();
				if(ImGui::Button("Réinitialiser##crt_width")) this->Parameters.width_factor=this->CRTRetroPreset.width_factor;
				ImGui::Unindent();
				
				ImGui::Text("Niveau de luminosité du noir:");
				ImGui::Indent();
				ImGui::SliderFloat("##crt_black_level", &(this->Parameters.black_level), 0., 20., "%.1f%%");
				active=active||ImGui::IsItemActive();
				ImGui::Unindent();
				
				ImGui::Text("Courbure de l'écran:");
				ImGui::Indent();
				ImGui::SliderFloat("##crt_curvature", &(this->Parameters.curvature), 0., 0.5, "%.3f");
				active=active||ImGui::IsItemActive();
				ImGui::Unindent();
				
				ImGui::Text("Durée de rétention de l'image:");
				ImGui::Indent();
				ImGui::SliderFloat("##crt_decay", &(this->Parameters.decay), 0., 1., "%.3fs");
				active=active||ImGui::IsItemActive();
				ImGui::Unindent();
				
				ImGui::Checkbox("Lignes de balayage",&(this->Parameters.scanline));
				ImGui::Checkbox("Sortie vidéo RGB",&(this->Parameters.rgb));
				if (ImGui::Checkbox("Filtre bilinéaire",&(this->Parameters.bilinear_filter))) this->updateTexture(true);
				ImGui::TreePop();
			}
			return active;
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"width factor");
			if (cJSON_IsNumber(c_param)){
				this->Parameters.width_factor=c_param->valuedouble;
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"black level");
			if (cJSON_IsNumber(c_param)){
				this->Parameters.black_level=c_param->valuedouble;
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"curvature");
			if (cJSON_IsNumber(c_param)){
				this->Parameters.curvature=c_param->valuedouble;
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"decay");
			if (cJSON_IsNumber(c_param)){
				this->Parameters.decay=c_param->valuedouble;
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"scanline");
			if (cJSON_IsBool(c_param)){
				this->Parameters.scanline=cJSON_IsTrue(c_param);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"rgb");
			if (cJSON_IsBool(c_param)){
				this->Parameters.rgb=cJSON_IsTrue(c_param);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"bilinear filter");
			if (cJSON_IsBool(c_param)){
				this->Parameters.bilinear_filter=cJSON_IsTrue(c_param);
			}
		}
		
		void exportConfig(cJSON* config){
			cJSON_AddNumberToObject(config,"width factor",this->Parameters.width_factor);
			cJSON_AddNumberToObject(config,"black level",this->Parameters.black_level);
			cJSON_AddNumberToObject(config,"curvature",this->Parameters.curvature);
			cJSON_AddNumberToObject(config,"decay",this->Parameters.decay);
			cJSON_AddBoolToObject(config,"scanline",this->Parameters.scanline);
			cJSON_AddBoolToObject(config,"rgb",this->Parameters.rgb);
			cJSON_AddBoolToObject(config,"bilinear filter",this->Parameters.bilinear_filter);
		}
};

#endif
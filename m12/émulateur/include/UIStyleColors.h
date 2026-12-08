#ifndef UI_STYLE_COLORS
#define UI_STYLE_COLORS

#include "cJSON/cJSON.h"
#include "imgui.h"

void StyleColorsFromJSON(ImGuiStyle* dst,cJSON* src){
	for (int i=0; i<ImGuiCol_COUNT; i++){
		
		const char* c_name = ImGui::GetStyleColorName(i);
		cJSON* c_data=cJSON_GetObjectItemCaseSensitive(src,c_name);
		
		unsigned char depth=0;
		while (cJSON_IsString(c_data)&&c_data->valuestring[0]!='#'){
			
			c_data=cJSON_GetObjectItemCaseSensitive(src,c_data->valuestring);
			
			depth++;
			if (depth>10) break;
		}
		
		if (cJSON_IsArray(c_data)){
			float c[4]={0.,0.,0.,1.};
			
			int c_size=cJSON_GetArraySize(c_data);
			c_data=c_data->child;
			if (c_size==4||c_size==3){
				for (int i=0;i<c_size;i++){
					if (cJSON_IsNumber(c_data)){
						c[i]=(float)c_data->valuedouble;
					}
					c_data=c_data->next;
				}
			}
			
			dst->Colors[i]=ImVec4(c[0],c[1],c[2],c[3]);
		}
		else if (cJSON_IsString(c_data)&&c_data->valuestring[0]=='#'){
			unsigned int cc[4]={0,0,0,0xFF};
			sscanf(c_data->valuestring, "#%02X%02X%02X%02X", &cc[0], &cc[1], &cc[2], &cc[3]);
			
			dst->Colors[i]=ImVec4(cc[0]/255.,cc[1]/255.,cc[2]/255.,cc[3]/255.);
		}
	}
}

cJSON* StyleColorsToJSON(ImGuiStyle* src){
	cJSON* dst=cJSON_CreateObject();
	for (int i=0; i<ImGuiCol_COUNT; i++){
		
		const char* c_name = ImGui::GetStyleColorName(i);
		ImVec4 c=src->Colors[i];
		
		cJSON* ca=cJSON_CreateArray();
		cJSON_AddItemToArray(ca,cJSON_CreateNumber(c.x));
		cJSON_AddItemToArray(ca,cJSON_CreateNumber(c.y));
		cJSON_AddItemToArray(ca,cJSON_CreateNumber(c.z));
		cJSON_AddItemToArray(ca,cJSON_CreateNumber(c.w));
		
		cJSON_AddItemToObject(dst,c_name,ca);
	}
	return dst;
}

void StyleColorsTweaker(ImGuiStyle* src){
	for (int i=0; i<ImGuiCol_COUNT; i++){
		const char* c_name = ImGui::GetStyleColorName(i);
		ImGui::ColorEdit4(c_name, (float*)&(src->Colors[i]), ImGuiColorEditFlags_AlphaBar);
	}
}

#endif
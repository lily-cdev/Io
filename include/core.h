#pragma once
#include <defines.h>
#include <includes.h>
#include <types.h>

struct Proto_Core {
    Font Face;
    enum Tabs Tab;
    Vector2 Resolution;
    int Stride;
    struct Submaterial Materials[8];
    Texture2D Pod;
    Texture2D Player;
    Texture2D Arrow;
};

struct Proto_Host {
    bool Session_Active;
    int Tri_Ct;
    struct Player Host;
    struct Player Client;
    RenderTexture2D Background;
    Texture2D Sand;
    b2WorldId World_ID;
    Resource_Node Nodes[256];
    int Node_Ct;
    struct Bloodstreak* Bloodstreaks;
    int Bloodstreak_Ct;
    int Bloodstreak_Max;
};

struct Proto_Interface {
    UI_Link Link;
    enum Typing_Field Typing;
    char Name[13];
    char Address[15];
    Vector2 Mouse;
};

struct Proto_Colors {
    Color Pure_White;
    Color Cherry_Pink;
    Color Abyss_Black;
    Color Basalt_Gray;
    Color Solid_Gray;
    Color Turquoise;
    Color Blood;
};

float Render_Textbox(Vector2 Carrier, enum Typing_Field Field, const char* Text, const int Max);
void Set_Field(Param Field, Param Unused);
void Set_Tab(Param Tab, Param Unused);
void Reset_Field(Param Field, Param Unused);
void Process_Input();
Vector2 Render_Button(Vector2 Pos, int Size, const char* Text, UI_Link Link);
void Start_Join(Param Unused, Param Unused2);
void Render_Main();
void Generate_Game();
void Spawn_Player(bool Spawning_Host);
Vector2 Pick_Spot();
void Push_Bloodstreak(struct Bloodstreak Substreak);

extern struct Proto_Core Core;
extern struct Proto_Host Host;
extern struct Proto_Interface Interface;
extern struct Proto_Colors Colors;
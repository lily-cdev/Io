#pragma once

typedef struct {
    Vector2 A;
    Vector2 B;
    Vector2 C;
} Tri;

typedef struct {
    Vector2 A;
    Vector2 B;
} Line;

enum Typing_Field {
    T_None,
    T_Name,
    T_LAN
};

enum Tabs {
    T_Menu,
    T_Lobby,
    T_Game
};

enum Resources {
    R_Titanium,
    R_Iron,
    R_Sulfur,
    R_Silica,
    R_Components,
    R_Meat,
    R_Skin,
    R_Bone
};

enum Playerstate {
    P_Free,
    P_Spawning,
    P_Mining,
    P_Crafting
};

typedef union {
    int Integer;
} Param;

typedef struct {
    void (*Carrier)(Param Parameter1, Param Parameter2);
    Param Parameter1;
    Param Parameter2;
} UI_Link;

struct Frag {
    Vector2 Vel;
    Vector2 Pos;
    float Size;
};

struct Player {
    bool Dead;
    float Health;
    b2Vec2 Pos;
    enum Playerstate State;
    Vector2 Fire_End;
    Vector2 Fire_Start;
    float Fire_Frames;
    bool Firing;
    float Ticker;
    int Inventory[8];
    int Mining_Node;
    b2BodyId Char;
    float Rotation;
};

struct Bloodstreak {
    Vector2 Start_Pos;
    Vector2 Pos;
    float Rot;
    float Vel;
    float Drag;
    float Size;
};

typedef struct {
    bool Active;
    float Dying;
    Vector2 Pos;
    RenderTexture2D Texture;
    enum Resources Material;
    struct Frag Frags[54];
    int Frag_Ct;
} Resource_Node;

struct Submaterial {
    char Name[64];
    Color Node_Color;
    int Frequency;
};
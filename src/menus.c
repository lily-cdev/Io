#include <core.h>

void Render_Menu() {
	Vector2 Carrier = Render_Button((Vector2){ 20, 20 }, 144, "set name:", (UI_Link){ .Carrier = &Set_Field, .Parameter1.Integer = T_Name });
	Carrier.y = 20;
	Render_Textbox(Carrier, T_Name, Interface.Name, 12);
	Carrier = Render_Button((Vector2){ 20, 160 }, 144, "join lan:", (UI_Link){ .Carrier = &Set_Field, .Parameter1.Integer = T_LAN });
	Carrier.y = 160;
	Carrier.x = Render_Textbox(Carrier, T_LAN, Interface.Address, 15);
	if (strlen(Interface.Address) >= 7) {
		Render_Button(Carrier, 144, "connect!", (UI_Link){ .Carrier = NULL });
	}
	Render_Button((Vector2){ 20, 300 }, 144, "host lan", (UI_Link){ .Carrier = &Set_Tab, .Parameter1.Integer = T_Lobby });
}

void Render_Lobby() {
	char Text[32] = "waiting for player";
	int Time = GetTime();
	switch (Time & 3) {
	case 1:
		strcat(Text, ".");
		break;
	case 2:
		strcat(Text, "..");
		break;
	case 3:
		strcat(Text, "...");
		break;
	default:
		break;
	}
	Vector2 Size = MeasureTextEx(Core.Face, Text, 144, 14);
	DrawTextEx(Core.Face, Text, (Vector2){ (Core.Resolution.x * 0.5f) - (Size.x * 0.5f), (Core.Resolution.y * 0.5f) - (Size.y * 0.5f) }, 144, 14, Colors.Abyss_Black);
	//TMP!!!!
	//Set_Tab((Param){ .Integer = T_Game }, (Param){ });
	//TMPEND!!!
}

float Anti_FPS = 1.0f / 60;

void Spawn_Player(bool Spawning_Host) {
	Vector2 Spot = Pick_Spot();
	struct Player* Ptr = (Spawning_Host ? &Host.Host : &Host.Client);
	b2Body_SetTransform(Ptr->Char, (b2Vec2){ Spot.x * px_to_ft, Spot.y * px_to_ft }, b2Body_GetRotation(Ptr->Char));
	Ptr->State = P_Spawning;
	Ptr->Ticker = 0.75f;
	Ptr->Dead = false;
	Ptr->Health = 150;
	Ptr->Mining_Node = -1;
}

Vector2 Pos;

#define translate(Victim) ((Vector2){ Victim.x + Pos.x - Host.Host.Pos.x, Victim.y + Pos.y - Host.Host.Pos.y})

void Render_Blood() {
	for (int C1 = 0; C1 < Host.Bloodstreak_Ct; C1++) {
		DrawLineEx(translate(Host.Bloodstreaks[C1].Start_Pos), translate(Host.Bloodstreaks[C1].Pos), 12.0f, Colors.Blood);
		DrawCircleV(translate(Host.Bloodstreaks[C1].Start_Pos), Host.Bloodstreaks[C1].Size, Colors.Blood);
		Host.Bloodstreaks[C1].Pos.x += cos(Host.Bloodstreaks[C1].Rot * DEG2RAD) * Host.Bloodstreaks[C1].Vel * GetFrameTime();
		Host.Bloodstreaks[C1].Pos.y += sin(Host.Bloodstreaks[C1].Rot * DEG2RAD) * Host.Bloodstreaks[C1].Vel * GetFrameTime();
		if (Host.Bloodstreaks[C1].Vel > 0) {
			Host.Bloodstreaks[C1].Vel = fmax(Host.Bloodstreaks[C1].Vel - (GetFrameTime() * Host.Bloodstreaks[C1].Drag), 0.0f);
		}
	}
};

void Host_Preloop() {
	for (int C1 = 0; C1 < 2; C1++) {
		struct Player* Ptr = (C1 == 0 ? &Host.Host : &Host.Client);
		Ptr->Pos = b2Body_GetPosition(Ptr->Char);
		Ptr->Pos.x *= ft_to_px;
		Ptr->Pos.y *= ft_to_px;
	}
	for (int C1 = 0; C1 < 2; C1++) {
		struct Player* Ptr = (C1 == 0 ? &Host.Host : &Host.Client);
		if (Ptr->Health <= 0 && !Ptr->Dead) {
			Ptr->Health = 0;
			Ptr->Dead = true;
			for (int C1 = 0; C1 < 64; C1++) {
				Push_Bloodstreak((struct Bloodstreak) {
					.Start_Pos = (Vector2){ Ptr->Pos.x, Ptr->Pos.y },
					.Vel = GetRandomValue(0, 120) + 500,
					.Rot = (C1 * 5.625f) + GetRandomValue(-5, 5),
					.Size = GetRandomValue(30, 50),
					.Drag = GetRandomValue(500, 700)
				});
			}
			Spawn_Player(!((bool)C1));
			Ptr->Pos = b2Body_GetPosition(Ptr->Char);
			Ptr->Pos.x *= ft_to_px;
			Ptr->Pos.y *= ft_to_px;
		}
	}
}

void Host_Postloop() {
	for (int C1 = 0; C1 < Host.Node_Ct; C1++) {
		if (Host.Nodes[C1].Dying > 0) {
			Host.Nodes[C1].Dying -= GetFrameTime();
			for (int C2 = 0; C2 < Host.Nodes[C1].Frag_Ct; C2++) {
				Host.Nodes[C1].Frags[C2].Pos.x += GetFrameTime() * Host.Nodes[C1].Frags[C2].Vel.x * Host.Nodes[C1].Dying;
				Host.Nodes[C1].Frags[C2].Pos.y += GetFrameTime() * Host.Nodes[C1].Frags[C2].Vel.y * Host.Nodes[C1].Dying;
			}
		}
	}

	//send the entire bundle to KLIENT
}

void Render_Game() {
	Pos = (Vector2){ Core.Resolution.x * 0.5f, Core.Resolution.y * 0.5f };
	for (int C1 = 0; C1 < 4; C1++) {
		Vector2 Offset = { 0 };
		if ((C1 & 1) != 0) {
			Offset.x = 5975;
		}
		if (C1 > 1) {
			Offset.y = 5975;
		}
		DrawTextureV(Host.Sand, translate(Offset), Colors.Pure_White);
	}
	for (int C1 = 0; C1 < Host.Node_Ct; C1++) {
		if (Host.Nodes[C1].Active) {
			float Scaled = (0.2f) * Host.Nodes[C1].Texture.texture.width; //tmp
			Rectangle Src = { 0, 0, Host.Nodes[C1].Texture.texture.width, Host.Nodes[C1].Texture.texture.height };
			Vector2 Origin = { Scaled * 0.5f, Scaled * 0.5f };
			Rectangle Dest = { translate(Host.Nodes[C1].Pos).x, translate(Host.Nodes[C1].Pos).y, Scaled, Scaled};
			DrawTexturePro(Host.Nodes[C1].Texture.texture, Src, Dest, Origin, 0.0f, Colors.Pure_White);
		} else if (Host.Nodes[C1].Dying > 0) {
			Color Subcolor = Colors.Basalt_Gray;
			Subcolor.a = Host.Nodes[C1].Dying * 85;
			for (int C2 = 0; C2 < Host.Nodes[C1].Frag_Ct; C2++) {
				DrawCircle(Host.Nodes[C1].Frags[C2].Pos.x + Pos.x - Host.Host.Pos.x, Host.Nodes[C1].Frags[C2].Pos.y + Pos.y - Host.Host.Pos.y, Host.Nodes[C1].Frags[C2].Size,
					Subcolor);
			}
		}
	}
	Render_Blood();
	if (Host.Host.Firing) {
		if (Host.Host.Fire_Frames > 0) {
			DrawLineEx(translate(Host.Host.Fire_Start), translate(Host.Host.Fire_End), Host.Host.Fire_Frames * 20, Colors.Turquoise);
			Host.Host.Fire_Frames -= GetFrameTime();
		} else {
			Host.Host.Fire_Frames = 0;
			Host.Host.Firing = false;
		}
	}
	for (int C1 = 0; C1 < 2; C1++) {
		struct Player* Ptr = (C1 == 0 ? &Host.Host : &Host.Client);
		if (Ptr->State == P_Spawning) {
			if (Ptr->Ticker > -0.5f) {
				Ptr->Ticker -= GetFrameTime();
			} else {
				Ptr->Ticker = 0;
				Ptr->State = P_Free;
			}
			float Scaled = ((fmaxf(Ptr->Ticker, 0) / 0.9375f) + 0.2f) * Core.Pod.width;
			DrawTexturePro(Core.Pod, (Rectangle){ 0, 0, Core.Pod.width, Core.Pod.height }, (Rectangle){ Ptr->Pos.x - Host.Host.Pos.x + Pos.x, Ptr->Pos.y -
				Host.Host.Pos.y + Pos.y, Scaled, Scaled }, (Vector2){ Scaled * 0.5f, Scaled * 0.5f }, 0.0f, Colors.Pure_White);
		} else {
			if (!Ptr->Dead) {
				float Size = Core.Player.width;
				DrawTexturePro(Core.Player, (Rectangle){ 0, 0, Size, Size }, (Rectangle){ Ptr->Pos.x - Host.Host.Pos.x + Pos.x, Ptr->Pos.y - Host.Host.Pos.y + Pos.y, Size,
					Size }, (Vector2){ Size * 0.5f, Size * 0.5f }, Ptr->Rotation, Colors.Pure_White);
			}
		}
	}
	Rectangle Src = { 0, 0, Host.Background.texture.width, -Host.Background.texture.height };
	//tmp
    DrawTextureRec(Host.Background.texture, Src, (Vector2){ -Host.Host.Pos.x + Pos.x, -Host.Host.Pos.y + Pos.y }, Colors.Pure_White);
	//endtmp
	if (fabsf(Host.Host.Pos.x - Host.Client.Pos.x) > Core.Resolution.x * 0.5f || fabsf(Host.Host.Pos.y - Host.Client.Pos.y) > Core.Resolution.y * 0.5f) {
		float Angle = atan2f(Host.Client.Pos.y - Host.Host.Pos.y, Host.Client.Pos.x - Host.Host.Pos.x);
		Vector2 Subpos = { (cosf(Angle) * 750) + Pos.x, (sinf(Angle) * 750) + Pos.y };
		float Size = Core.Arrow.width;
		DrawTexturePro(Core.Arrow, (Rectangle){ 0, 0, Size, Size }, (Rectangle){ Subpos.x, Subpos.y, Size, Size }, (Vector2){ Size * 0.5f, Size * 0.5f }, (Angle *
			RAD2DEG) + 90, Colors.Pure_White);
	}
	b2World_Step(Host.World_ID, Anti_FPS, 4);
	if (Host.Host.State == P_Free || Host.Host.State == P_Mining) {
		bool In_Range = false;
		for (int C1 = 0; C1 < Host.Node_Ct; C1++) {
			if (Host.Nodes[C1].Active && sqrtf(sqr(Host.Nodes[C1].Pos.x - Host.Host.Pos.x) + sqr(Host.Nodes[C1].Pos.y - Host.Host.Pos.y)) < 440) {
				char Carrier[64];
				snprintf(Carrier, sizeof(Carrier), "e | mine %s", Core.Materials[Host.Nodes[C1].Material].Name);
				Vector2 Size = MeasureTextEx(Core.Face, Carrier, 100, 10);
				Vector2 Subpos = { (Core.Resolution.x * 0.5f) - (Size.x * 0.5f), 2000 };
				DrawRectangle(Subpos.x - 20, Subpos.y - 20, Size.x + 40, Size.y + 40, Colors.Pure_White);
				if (Host.Host.State == P_Mining) {
					if (Host.Host.Ticker > 0) {
						Host.Host.Ticker -= GetFrameTime();
					} else {
						Host.Host.Ticker = 0;
						Host.Host.State = P_Free;
						Host.Host.Mining_Node = -1;
						Host.Nodes[C1].Active = false;
						Host.Host.Inventory[Host.Nodes[C1].Material]++;
						Host.Nodes[C1].Dying = 3;
						Host.Nodes[C1].Frag_Ct = GetRandomValue(24, 54);
						for (int C2 = 0; C2 < Host.Nodes[C1].Frag_Ct; C2++) {
							Host.Nodes[C1].Frags[C2].Size = GetRandomValue(5, 30);
							Host.Nodes[C1].Frags[C2].Vel = (Vector2){
								GetRandomValue(-40, 40),
								GetRandomValue(-40, 40)
							};
							Host.Nodes[C1].Frags[C2].Pos = Host.Nodes[C1].Pos;
						}
					}
					DrawRectangle(Subpos.x - 20, Subpos.y - 20, (Size.x + 40) * (1 - Host.Host.Ticker), Size.y + 40, Colors.Cherry_Pink);
				}
				DrawTextEx(Core.Face, Carrier, Subpos, 100, 10, Colors.Abyss_Black);
				In_Range = true;
				break;
			}
		}
		if (Host.Host.State == P_Mining && !In_Range) {
			Host.Host.State = P_Free;
			Host.Host.Mining_Node = -1;
		}
	}
	for (int C1 = 0; C1 < 8; C1++) {
		char Carrier[64];
		snprintf(Carrier, sizeof(Carrier), "%s -> %i", Core.Materials[C1].Name,  Host.Host.Inventory[C1]);
		DrawTextEx(Core.Face, Carrier, (Vector2){ 20, (C1 * 90) + 20 }, 90, 9, Colors.Abyss_Black);
	}
}

void (*Tab_Functions[3])() = { &Render_Menu, &Render_Lobby, &Render_Game };

void Render_Main() {
	if (Core.Tab == T_Game) {
		Host_Preloop();
	}
	Tab_Functions[Core.Tab]();
	if (Core.Tab == T_Game) {
		Host_Postloop();
	}
}
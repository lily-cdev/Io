#include <core.h>

float Render_Textbox(Vector2 Carrier, enum Typing_Field Field, const char* Text, const int Max) {
	Carrier.x += 140;
	int Len = strlen(Text);
	Vector2 Subcarrier = Render_Button(Carrier, 144, Text, (UI_Link){ .Carrier = &Reset_Field, .Parameter1.Integer = Field });
	if (Len == 0) {
		Subcarrier = (Vector2){ Carrier.x, Carrier.y + MeasureTextEx(Core.Face, "a", 144, 14).y };
	}
	Carrier.y += 20;
	char* Underscores = malloc(Max);
	memset(Underscores, '_', Max);
	if (Interface.Typing == Field && Len < Max) {
		Underscores[strlen(Text)] = '*';
	}
	DrawTextEx(Core.Face, Underscores, Carrier, 144, 14, Colors.Abyss_Black);
	float Yield = Carrier.x + MeasureTextEx(Core.Face, Text, 144, 14).x + 140;
	free(Underscores);
	return Yield;
}

void Start_Join(Param Unused, Param Unused2) {
	puts("starting");
}

void Set_Field(Param Field, Param Unused) {
	Interface.Typing = ((Interface.Typing == Field.Integer) ? T_None : Field.Integer);
}

void Set_Tab(Param Tab, Param Unused) {
	Core.Tab = Tab.Integer;
	Interface.Typing = T_None;
	if (Tab.Integer == T_Game) {
		Generate_Game();
	}
}

void Reset_Field(Param Field, Param Unused) {
	switch (Field.Integer) {
	case T_Name:
		Interface.Name[0] = '\0';
		break;
	case T_LAN:
		Interface.Address[0] = '\0';
		break;
	default:
		break;
	}
}

Vector2 Render_Button(Vector2 Pos, int Size, const char* Text, UI_Link Link) {
	Vector2 Carrier = MeasureTextEx(Core.Face, Text, Size, (int)(Size * 0.1f));
	if (Interface.Mouse.x > Pos.x && Interface.Mouse.y > Pos.y && Interface.Mouse.x < Pos.x + Carrier.x && Interface.Mouse.y < Pos.y + Carrier.y) {
		Interface.Link = Link;
		DrawTextEx(Core.Face, Text, Pos, Size, (int)(Size * 0.1f), Colors.Cherry_Pink);
	} else {
		DrawTextEx(Core.Face, Text, Pos, Size, (int)(Size * 0.1f), Colors.Abyss_Black);
	}
	return (Vector2){ Pos.x + Carrier.x, Pos.y + Carrier.y };
}

void Push_Bloodstreak(struct Bloodstreak Substreak) {
	Substreak.Pos = Substreak.Start_Pos;
	Host.Bloodstreak_Ct++;
	if (Host.Bloodstreak_Ct > Host.Bloodstreak_Max) {
		Host.Bloodstreak_Max += 32;
		Host.Bloodstreaks = realloc(Host.Bloodstreaks, sizeof(struct Bloodstreak) * Host.Bloodstreak_Max);
	}
	Host.Bloodstreaks[Host.Bloodstreak_Ct - 1] = Substreak;
}

void Process_Input() {
	int Len;
	switch (Interface.Typing) {
	case T_None:
		if (IsKeyPressed(KEY_F11)) {
			ToggleFullscreen();
		}
		if (Core.Tab == T_Game) {
			Host.Host.Rotation = atan2f(Interface.Mouse.y - (Core.Resolution.y * 0.5f), Interface.Mouse.x - (Core.Resolution.x * 0.5f)) * RAD2DEG;
			if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !Interface.Link.Carrier && Host.Host.State == P_Free && !Host.Host.Dead) {
				Vector2 Dir = {
					cosf(Host.Host.Rotation * DEG2RAD),
					sinf(Host.Host.Rotation * DEG2RAD)
				};
				Host.Host.Fire_End = (Vector2){
					(Dir.x * 8000) + Host.Host.Pos.x,
					(Dir.y * 8000) + Host.Host.Pos.y
				};
				Host.Host.Fire_Start = (Vector2){
					(Dir.x * 232) + Host.Host.Pos.x,
					(Dir.y * 232) + Host.Host.Pos.y
				};
				Host.Host.Firing = true;
				Host.Host.Fire_Frames = 0.5f;
				//check for walls first
				float Enemy_Dist = sqrtf(sqr(Host.Host.Pos.x - Host.Client.Pos.x) + sqr(Host.Host.Pos.y - Host.Client.Pos.y));
				float Along = ((Host.Client.Pos.x - Host.Host.Pos.x) * Dir.x) + ((Host.Client.Pos.y - Host.Host.Pos.y) * Dir.y);
				Vector2 Proj_Pos = {
					(cosf(Host.Host.Rotation * DEG2RAD) * Enemy_Dist) + Host.Host.Pos.x,
					(sinf(Host.Host.Rotation * DEG2RAD) * Enemy_Dist) + Host.Host.Pos.y
				};
				if (sqrtf(sqr(Proj_Pos.x - Host.Client.Pos.x) + sqr(Proj_Pos.y - Host.Client.Pos.y)) < 70) {
					float Hit_Dist = Along + sqrtf(sqr(70) - (sqr(Host.Client.Pos.x - Host.Host.Pos.x) + sqr(Host.Client.Pos.y - Host.Host.Pos.y) - sqr(Along)));
					Vector2 Hit_Pos = { (Dir.x * Hit_Dist) + Host.Host.Pos.x, (Dir.y * Hit_Dist) + Host.Host.Pos.y };
					Host.Host.Fire_End = Hit_Pos;
					int Max = GetRandomValue(12, 18);
					for (int C1 = 0; C1 < Max; C1++) {
						Push_Bloodstreak((struct Bloodstreak){
							.Start_Pos = Hit_Pos,
							.Vel = (70/*damage*/ * 4.5f) + GetRandomValue(0, 120),
							.Rot = Host.Host.Rotation + GetRandomValue(-30, 30),
							.Size = GetRandomValue(20, 40),
							.Drag = GetRandomValue(500, 700)
						});
					}
					Host.Client.Health = fmaxf(Host.Client.Health - 70, 0);
					puts("hit");
				} else {
					puts("miss");
				}
			}
			Vector2 Dir = { };
			if (Host.Host.State == P_Free && !Host.Host.Dead) {
				if (IsKeyDown(KEY_W)) {
					Dir.y -= 1;
				}
				if (IsKeyDown(KEY_A)) {
					Dir.x -= 1;
				}
				if (IsKeyDown(KEY_S)) {
					Dir.y += 1;
				}
				if (IsKeyDown(KEY_D)) {
					Dir.x += 1;
				}
			}
			if (Vector2LengthSqr(Dir) > epsilon) {
				Dir = Vector2Normalize(Dir);
			}
			int Speed = (IsKeyDown(KEY_LEFT_SHIFT) ? 35 : 10);
			b2Vec2 Vel = { Dir.x * Speed, Dir.y * Speed };
			b2Body_SetLinearVelocity(Host.Host.Char, Vel);
			if (IsKeyPressed(KEY_T) && !Host.Host.Dead) {
				if (Host.Host.State == P_Free) {
					Host.Host.State = P_Crafting;
				} else if (Host.Host.State == P_Crafting) {
					Host.Host.State = P_Free;
				}
			}
			if (Host.Host.State == P_Free && IsKeyPressed(KEY_E)) {
				for (int C1 = 0; C1 < Host.Node_Ct; C1++) {
					if (Host.Nodes[C1].Active && Host.Host.Mining_Node == -1 && sqrtf(sqr(Host.Nodes[C1].Pos.x - Host.Host.Pos.x) + sqr(Host.Nodes[C1].Pos.y -
						Host.Host.Pos.y)) < 440) {
						Host.Host.State = P_Mining;
						Host.Host.Ticker = 1;
						Host.Host.Mining_Node = C1;
						break;
					}
				}
			}
		}
		break;
	case T_Name:
		Len = strlen(Interface.Name);
		if (Len < 12) {
			int Key = GetCharPressed();
			if (Key >= 33 && Key <= 126) {
				Interface.Name[Len] = Key;
				Interface.Name[Len + 1] = '\0';
			}
		}
		if (IsKeyPressed(KEY_BACKSPACE) && Len > 0) {
			Interface.Name[Len - 1] = '\0';
		}
		break;
	case T_LAN:
		Len = strlen(Interface.Address);
		if (Len < 15) {
			int Key = GetCharPressed();
			if ((Key >= '0' && Key <= '9') || Key == '.') {
				Interface.Address[Len] = Key;
				Interface.Address[Len + 1] = '\0';
			}
		}
		if (IsKeyPressed(KEY_BACKSPACE) && Len > 0) {
			Interface.Address[Len - 1] = '\0';
		}
		break;
	default:
		break;
	}
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && Interface.Link.Carrier) {
		Interface.Link.Carrier(Interface.Link.Parameter1, Interface.Link.Parameter2);
	}
	Interface.Link.Carrier = NULL;
}
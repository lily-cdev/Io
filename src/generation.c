#include <core.h>

typedef struct {
	__m256 X;
	__m256 Y;
} Vector256;

int32_t Seed;

//i can't be fucked to write random_gradient myself
static inline __m256i rotl16_epi32(__m256i x)
{
	return _mm256_or_si256(
		_mm256_slli_epi32(x, 16),
		_mm256_srli_epi32(x, 16)
	);
}

Vector256 Random_Gradient(__m256 IX, __m256 IY)
{
	// Grid coordinates are integral-valued floats.
	__m256i A = _mm256_cvttps_epi32(IX);
	__m256i B = _mm256_cvttps_epi32(IY);
	A = _mm256_xor_si256(A, _mm256_set1_epi32(Seed));

	A = _mm256_mullo_epi32(
		A, _mm256_set1_epi32((int32_t)3284157443u));

	B = _mm256_xor_si256(B, rotl16_epi32(A));

	B = _mm256_mullo_epi32(
		B, _mm256_set1_epi32((int32_t)1911520717u));

	A = _mm256_xor_si256(A, rotl16_epi32(B));

	A = _mm256_mullo_epi32(
		A, _mm256_set1_epi32((int32_t)2048419325u));

	// Interpret the 32-bit hash as an unsigned integer.
	__m256 Angle = _mm256_cvtepi32_ps(A);

	__m256 Negative = _mm256_castsi256_ps(
		_mm256_cmpgt_epi32(_mm256_setzero_si256(), A));

	Angle = _mm256_add_ps(
		Angle,
		_mm256_and_ps(
			Negative, _mm256_set1_ps(4294967296.0f)));

	// Map [0, 2^32) to [0, 2*pi).
	Angle = _mm256_mul_ps(
		Angle, _mm256_set1_ps(3.14159265358979323846f /
							2147483648.0f));

	// AVX2 has no native sin/cos. Evaluate eight lanes scalarly.
	float angles[8];
	float gx[8], gy[8];

	_mm256_storeu_ps(angles, Angle);

	for (int i = 0; i < 8; ++i) {
		gx[i] = sinf(angles[i]);
		gy[i] = cosf(angles[i]);
	}

	Vector256 result = {
		_mm256_loadu_ps(gx),
		_mm256_loadu_ps(gy)
	};

	return result;
}
//endtmp

__m256 Dot_Grid_Grad(Vector256 Point, __m256 IX, __m256 IY) {
	Vector256 Gradient = Random_Gradient(IX, IY);
	Vector256 Dot = { _mm256_sub_ps(Point.X, IX), _mm256_sub_ps(Point.Y, IY) };
	return _mm256_add_ps(_mm256_mul_ps(Dot.X, Gradient.X), _mm256_mul_ps(Dot.Y, Gradient.Y));
}

__m256 Interpolate(Vector256 Input, __m256 Weight) {
	return _mm256_add_ps(_mm256_mul_ps(_mm256_mul_ps(_mm256_sub_ps(Input.Y, Input.X), _mm256_sub_ps(_mm256_set1_ps(3.0f), _mm256_mul_ps(_mm256_set1_ps(2), Weight))),
		_mm256_mul_ps(Weight, Weight)), Input.X);
}

__m256 Perlin(Vector256 Point) {
	__m256 X0 = _mm256_round_ps(Point.X, _MM_FROUND_FLOOR | _MM_FROUND_NO_EXC);
	__m256 Y0 = _mm256_round_ps(Point.Y, _MM_FROUND_FLOOR | _MM_FROUND_NO_EXC);
	__m256 One = _mm256_set1_ps(1);
	__m256 X1 = _mm256_add_ps(X0, One);
	__m256 Y1 = _mm256_add_ps(Y0, One);
	Vector256 Sample = { _mm256_sub_ps(Point.X, X0), _mm256_sub_ps(Point.Y, Y0) };
	Vector256 Horizontal = { Dot_Grid_Grad(Point, X0, Y0), Dot_Grid_Grad(Point, X1, Y0) };
	Vector256 Vertical = { Dot_Grid_Grad(Point, X0, Y1), Dot_Grid_Grad(Point, X1, Y1) };
	Vector256 Subyield = { Interpolate(Horizontal, Sample.X), Interpolate(Vertical, Sample.X) };
	return Interpolate(Subyield, Sample.Y);
}

uint8_t* Noise(Vector2 Size) {
	uint8_t* Yield = malloc(sizeof(uint8_t) * Size.x * Size.y);
	float Gridsize = Size.x * 0.1f;
	for (int X = 0; X < Size.x; X++) {
		for (int Y = 0; Y < Size.y; Y++) {
			__m256 Frequency = _mm256_setr_ps(1, 2, 4, 8, 16, 32, 64, 128);
			__m256 Amplitude = _mm256_setr_ps(1, 0.5f, 0.25f, 0.125f, 0.0625f, 0.03125f, 0.015625f, 0.0078125f);
			float Values[8];
			_mm256_storeu_ps(Values, _mm256_mul_ps(Perlin((Vector256){ _mm256_mul_ps(_mm256_set1_ps(X / Gridsize), Frequency), _mm256_mul_ps(_mm256_set1_ps(Y / Gridsize),
				Frequency) }), Amplitude));
			float Value = 0;
			for (int C1 = 0; C1 < 8; C1++) {
				Value += Values[C1];
			}
			Value *= 1.2f;
			Value = fminf(fmaxf(Value, -1.0f), 1.0f);
			Yield[(int)((Y * Size.x) + X)] = ((Value + 1.0f) * 0.5f) * 255;
		}
		PollInputEvents();
	}
	return Yield;
}

int Size = 50;
Line* Subboundaries;//free!
int Line_Ct;
int Hypoline_Ct;

void Generate_Node(Vector2 Pos) {
	int Halfsize = 640;
	RenderTexture2D Carrier = LoadRenderTexture(Halfsize * 2, Halfsize * 2);//free!
	float Sliver = 360.0f * 0.03125f;
	float Radii[32];
	BeginTextureMode(Carrier);
	ClearBackground(BLANK);
	float Scalar = GetRandomValue(5, 10) * 0.1f;
	float Min = 1e9;
	for (int C1 = 0; C1 < 32; C1++) {
		Radii[C1] = GetRandomValue(490, Halfsize);
		Radii[C1] *= Scalar;
		Min = fminf(Min, Radii[C1]);
	}
	Min = fmaxf(Min - 25, 0);
	for (int C1 = 0; C1 < 32; C1++) {
		int Next = (C1 + 1) & 31;
		DrawTriangle((Vector2){ Halfsize, Halfsize }, (Vector2){ (cosf(Next * Sliver * DEG2RAD) * Radii[Next]) + Halfsize, (sinf(Next * Sliver * DEG2RAD) * Radii[Next]) +
			Halfsize }, (Vector2){ (cosf(C1 * Sliver * DEG2RAD) * Radii[C1]) + Halfsize, (sinf(C1 * Sliver * DEG2RAD) * Radii[C1]) + Halfsize }, Colors.Basalt_Gray);
	}
	enum Resources Subresource = 0;
	int Value = GetRandomValue(0, 99);
	for (int C1 = 0; C1 < 4; C1++) {
		if (Value < Core.Materials[C1].Frequency) {
			Subresource = C1;
			break;
		}
	}
	for (int C1 = 0; C1 < GetRandomValue(25, 50); C1++) {
		Vector2 Subpos = { GetRandomValue(0, Halfsize * 2), GetRandomValue(0, Halfsize * 2) };
		while (sqrtf(sqr(Subpos.x - Halfsize) + sqr(Subpos.y - Halfsize)) > Min) {
			Subpos = (Vector2){ GetRandomValue(0, Halfsize * 2), GetRandomValue(0, Halfsize * 2) };
		}
		DrawCircle(Subpos.x, Subpos.y, GetRandomValue(10, 25), Core.Materials[Subresource].Node_Color);//sprinkle tris and quads
	}
	EndTextureMode();
	Host.Nodes[Host.Node_Ct] = (Resource_Node){
		.Active = true,
		.Pos = Pos,
		.Texture = Carrier,
		.Material = Subresource
	};
	Host.Node_Ct++;
}

bool In_Bounds(int Index) {
	return (Index % Core.Stride) < Core.Stride - 1 && Index + Core.Stride < sqr(Core.Stride);
}

bool Check_Tri1(const uint8_t* Carrier, int Index) {
	return In_Bounds(Index) && Carrier[Index] < 95 && Carrier[Index + 1] < 95 && Carrier[Core.Stride + Index] < 95;
}

bool Check_Tri2(const uint8_t* Carrier, int Index) {
	return In_Bounds(Index) && Carrier[Index + 1] < 95 && Carrier[Core.Stride + Index] < 95 && Carrier[Core.Stride + Index + 1] < 95;
}
//tmp
static bool Full_Cell(const uint8_t* Carrier, int Index) {
	return In_Bounds(Index) &&
		Carrier[Index] < 95 && Carrier[Index + 1] < 95 &&
		Carrier[Core.Stride + Index] < 95 && Carrier[Core.Stride + Index + 1] < 95;
}
/*etmp*/

bool Check_Tri3(const uint8_t* Carrier, int Index) {
	return In_Bounds(Index) && !Full_Cell(Carrier, Index) && Carrier[Index] < 95 && Carrier[Index + 1] < 95 && Carrier[Core.Stride + Index + 1] < 95;
}

bool Check_Tri4(const uint8_t* Carrier, int Index) {
	return In_Bounds(Index) && !Full_Cell(Carrier, Index) && Carrier[Index] < 95 && Carrier[Core.Stride + Index] < 95 && Carrier[Core.Stride + Index + 1] < 95;
}

void Push_Tri(Tri T) {
	Vector2 A = (Vector2){ T.A.x * Size, T.A.y * Size };
	Vector2 B = (Vector2){ T.B.x * Size, T.B.y * Size };
	Vector2 C = (Vector2){ T.C.x * Size, T.C.y * Size };
	Subboundaries[Line_Ct] = (Line){ A, B };
	Line_Ct++;
	Subboundaries[Line_Ct] = (Line){ B, C };
	Line_Ct++;
	Subboundaries[Line_Ct] = (Line){ C, A };
	Line_Ct++;
}

bool Vec_Compare(Vector2 A, Vector2 B) {
	return fabsf(A.x - B.x) < epsilon && fabsf(A.y - B.y) < epsilon;
}

#define subdraw do { DrawTriangle((Vector2){ T.A.x * Size, T.A.y * Size }, (Vector2){ T.C.x * Size, T.C.y * Size }, (Vector2){ T.B.x * Size, T.B.y * Size }, \
	Colors.Solid_Gray); Subtri_Ct++; } while (0)

Vector2 Pick_Spot() {
	Vector2 Try_Pos;
	for (int C1 = 0; C1 < 5000; C1++) {
		Try_Pos = (Vector2){ GetRandomValue(200, (Core.Stride * Size) - 200), GetRandomValue(200, (Core.Stride * Size) - 200) };
		bool Valid = true;
		for (int C2 = 0; C2 < Hypoline_Ct; C2++) {
			if ((sqrtf(sqr(Try_Pos.x - Subboundaries[C2].A.x) + sqr(Try_Pos.y - Subboundaries[C2].A.y)) < 200) || (sqrtf(sqr(Try_Pos.x - Subboundaries[C2].B.x) +
				sqr(Try_Pos.y - Subboundaries[C2].B.y)) < 200)) {
				Valid = false;
				break;
			}
		}
		for (int C2 = 0; C2 < Host.Node_Ct; C2++) {
			if (sqrtf(sqr(Try_Pos.x - Host.Nodes[C2].Pos.x) + sqr(Try_Pos.y - Host.Nodes[C2].Pos.y)) < 400) {
				Valid = false;
				break;
			}
		}
		if (Valid) {
			return Try_Pos;
			break;
		}
	}
	return (Vector2){ 0, 0 };
}

void Generate_Game() {
	uint32_t Substate = GetRandomValue(0, INT32_MAX);
	Color Subcolors[4] = {
		(Color){ 246, 215, 176, 255 },
		(Color){ 242, 210, 169, 255 },
		(Color){ 231, 196, 150, 255 },
		(Color){ 225, 191, 146, 255 }
	};
	uint8_t* Pixels = malloc(sqr(5975) * 3);
	for (int C1 = 0; C1 < sqr(5975) * 3; C1 += 3) {
		Substate = (Substate * 2891336453u) + 747796405u;
		Substate ^= Substate >> 16;
		Color C = Subcolors[Substate >> 30];
		Pixels[C1] = C.r;
		Pixels[C1 + 1] = C.g;
		Pixels[C1 + 2] = C.b;
	}
	Host.Sand = LoadTextureFromImage((Image){
		.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8,
		.data = Pixels,
		.width = 5975,
		.height = 5975,
		.mipmaps = 1
	});//free!
	free(Pixels);
	Host.Session_Active = true;
	Seed = GetRandomValue(INT32_MIN, INT32_MAX);
	int Tri_Ct = 0;
	uint8_t* Carrier = Noise((Vector2){ Core.Stride, Core.Stride });
	for (int C1 = 0; C1 < sqr(Core.Stride); C1++) {
		if (Check_Tri1(Carrier, C1)) {
			Tri_Ct++;
		}
		if (Check_Tri2(Carrier, C1)) {
			Tri_Ct++;
		}
		if (Check_Tri3(Carrier, C1)) {
			Tri_Ct++;
		}
		if (Check_Tri4(Carrier, C1)) {
			Tri_Ct++;
		}
	}
	Subboundaries = malloc(sizeof(Line) * Tri_Ct * 3);//free!
	int Subtri_Ct = 0;
	Line_Ct = 0;
	Host.Background = LoadRenderTextureEx(Core.Stride * Size, Core.Stride * Size, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);//free!
	BeginTextureMode(Host.Background);
	ClearBackground(BLANK);
	for (int C1 = 0; C1 < sqr(Core.Stride); C1++) {
		Vector2 Root = { C1 % Core.Stride, C1 / Core.Stride };
		if (Check_Tri1(Carrier, C1)) {
			Tri T = (Tri){ Root, (Vector2){ Root.x + 1, Root.y }, (Vector2){ Root.x, Root.y + 1 } };
			Push_Tri(T);
			subdraw;
		}
		if (Check_Tri2(Carrier, C1)) {
			Tri T = (Tri){ (Vector2){ Root.x + 1, Root.y }, (Vector2){ Root.x + 1, Root.y + 1 }, (Vector2){ Root.x, Root.y + 1 } };
			Push_Tri(T);
			subdraw;
		}
		if (Check_Tri3(Carrier, C1)) {
			Tri T = (Tri){ Root, (Vector2){ Root.x + 1, Root.y }, (Vector2){ Root.x + 1, Root.y + 1 } };
			Push_Tri(T);
			subdraw;
		}
		if (Check_Tri4(Carrier, C1)) {
			Tri T = (Tri){ Root, (Vector2){ Root.x + 1, Root.y + 1 }, (Vector2){ Root.x, Root.y + 1 } };
			Push_Tri(T);
			subdraw;
		}
	}
	EndTextureMode();
	int Subline_Ct = Line_Ct;
	Hypoline_Ct = Line_Ct;
	int Max = GetRandomValue(10, 30);
	for (int C1 = 0; C1 < Max; C1++) {
		Generate_Node(Pick_Spot());
	}
	Line_Ct = 0;
	Line* Boundaries = malloc(sizeof(Line) * Tri_Ct * 3);
	for (int C1 = 0; C1 < Subline_Ct; C1++) {
		bool Unmatched = true;
		for (int C2 = 0; C2 < Subline_Ct; C2++) {
			if (C1 == C2) {
				continue;
			}
			if ((Vec_Compare(Subboundaries[C1].A, Subboundaries[C2].A) && Vec_Compare(Subboundaries[C1].B, Subboundaries[C2].B)) ||
				(Vec_Compare(Subboundaries[C1].A, Subboundaries[C2].B) && Vec_Compare(Subboundaries[C1].B, Subboundaries[C2].A))) {
				Unmatched = false;
				break;
			}
		}
		if (Unmatched) {
			Boundaries[Line_Ct] = Subboundaries[C1];
			Line_Ct++;
		}
	}
	free(Carrier);
	b2WorldDef Def = b2DefaultWorldDef();
	Def.gravity = (b2Vec2){ };
	Host.World_ID = b2CreateWorld(&Def);//free
	for (int C1 = 0; C1 < Line_Ct; C1++) {
		b2BodyDef Subdef = b2DefaultBodyDef();
		Subdef.type = b2_staticBody;
		b2BodyId Carrier = b2CreateBody(Host.World_ID, &Subdef);
		b2Segment Segment = {
			.point1 = { Boundaries[C1].A.x * px_to_ft, Boundaries[C1].A.y * px_to_ft },
			.point2 = { Boundaries[C1].B.x * px_to_ft, Boundaries[C1].B.y * px_to_ft }
		};
		b2ShapeDef Hypodef = b2DefaultShapeDef();
		b2CreateSegmentShape(Carrier, &Hypodef, &Segment);
	}
	free(Boundaries);
	b2BodyDef Subdef = b2DefaultBodyDef();
	Subdef.type = b2_dynamicBody;
	Subdef.position = (b2Vec2){ };
	Subdef.motionLocks.angularZ = true;
	Host.Host.Char = b2CreateBody(Host.World_ID, &Subdef);
	b2Circle Subcircle = { .radius = px_to_ft * 70 };
	b2ShapeDef Hypodef = b2DefaultShapeDef();
	Hypodef.material.friction = 0;
	b2CreateCircleShape(Host.Host.Char, &Hypodef, &Subcircle);
	Spawn_Player(true);
	Host.Client.Char = b2CreateBody(Host.World_ID, &Subdef);
	b2CreateCircleShape(Host.Client.Char, &Hypodef, &Subcircle);
	Spawn_Player(false);
}

#undef subdraw
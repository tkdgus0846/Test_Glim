#pragma once

struct Circle
{
public:
	int				posX = -1, posY = -1;
	int				radius;
	int				thickness = 1;
	bool			isFilled = true;
	unsigned char	grayByte;

	// 외부에서 호출할 이미지의 버퍼를 채워넣는 함수
	void Draw(unsigned char* fm, int pitch, int w, int h);
	// 마우스 충돌검사 함수
	bool HitTest(int mouseX, int mouseY);

	void Initialize();
	bool IsValid();

private:
	// 픽셀이 캔버스 밖에있는지 검증하고 채워넣는 함수
	void PutPixel(unsigned char* fm, int pitch, int w, int h, int x, int y, unsigned char v);
	// [안이 차있는 원] 버퍼를 채우는 함수
	void DrawFilled(unsigned char* fm, int pitch, int w, int h);
	// [테두리 원] 버퍼를 채우는 함수
	void DrawOutline(unsigned char* fm, int pitch, int w, int h);
};


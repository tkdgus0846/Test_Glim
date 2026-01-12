#include "pch.h"
#include "Circle.h"

void Circle::Draw(unsigned char* fm, int pitch, int w, int h)
{
    if (radius <= 0.f)
        return;

    if (isFilled)
        DrawFilled(fm, pitch, w, h);
    else
        DrawOutline(fm, pitch, w, h);
}

bool Circle::HitTest(int mouseX, int mouseY)
{
    int r2 = radius * radius;
    int dx = mouseX - posX;
    int dy = mouseY - posY;

    if (dx * dx + dy * dy <= r2)
        return true;

    return false;
}

void Circle::Initialize()
{
    posX = -1;
    posY = -1;
}

bool Circle::IsValid()
{
    return posX != -1 && posY != -1;
}

void Circle::PutPixel(unsigned char* fm, int pitch, int w, int h, int x, int y, unsigned char v)
{
	if (x < 0 || y < 0 || x >= w || y >= h)
		return;
	fm[y * pitch + x] = v;
}

void Circle::DrawFilled(unsigned char* fm, int pitch, int w, int h)
{
    if (radius <= 0 || fm == nullptr)
        return;

    int r2 = (2 * radius) * (2 * radius);

    for (int y = posY - radius; y <= posY + radius; ++y)
    {
        int dy = (2 * y + 1) - (2 * posY);
        int dy2 = dy * dy;

        for (int x = posX - radius; x <= posX + radius; ++x)
        {
            int dx = (2 * x + 1) - (2 * posX);
            int d2 = dx * dx + dy2;

            if (d2 <= r2)
                PutPixel(fm, pitch, w, h, x, y, grayByte);
        }
    }
}

void Circle::DrawOutline(unsigned char* fm, int pitch, int w, int h)
{
    if (radius <= 0 || thickness <= 0 || fm == nullptr)
        return;

    const int halfOut = (thickness + 1) / 2;
    const int halfIn = thickness / 2;

    int rOut = radius + halfOut;
    int rIn = radius - halfIn;
    if (rIn < 0) rIn = 0;

    int rOut2 = (2 * rOut) * (2 * rOut);
    int rIn2 = (2 * rIn) * (2 * rIn);

    int yStart = max(0, posY - rOut);
    int yDest = min(h - 1, posY + rOut);
    int xStart = max(0, posX - rOut);
    int xDest = min(w - 1, posX + rOut);

    for (int y = yStart; y <= yDest; ++y)
    {
        int dy = (2 * y + 1) - (2 * posY);
        int dy2 = dy * dy;

        for (int x = xStart; x <= xDest; ++x)
        {
            int dx = (2 * x + 1) - (2 * posX);
            int d2 = dx * dx + dy2;

            if (d2 <= rOut2 && d2 >= rIn2)
                PutPixel(fm, pitch, w, h, x, y, grayByte);
        }
    }
}

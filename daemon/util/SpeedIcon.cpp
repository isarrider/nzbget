/*
 *  This file is part of nzbget. See <https://nzbget.com>.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "nzbget.h"

#include "SpeedIcon.h"

#include <algorithm>
#include <utility>

namespace SpeedIcon
{
namespace
{
constexpr uint32_t BACKGROUND = 0xFF000000;
constexpr uint32_t FRAME = 0xFF5A5A5A;

constexpr uint32_t BLUE = 0xFF4AA8FF;
constexpr uint32_t GREEN = 0xFF3DDC64;
constexpr uint32_t ORANGE = 0xFFFF9A1F;
constexpr uint32_t WHITE = 0xFFFFFFFF;

class Canvas
{
public:
	explicit Canvas(int size) : m_size(size), m_pixels(static_cast<size_t>(size) * size, BACKGROUND) {}

	void Fill(int left, int top, int width, int height, uint32_t color)
	{
		for (int y = std::max(top, 0); y < std::min(top + height, m_size); ++y)
		{
			for (int x = std::max(left, 0); x < std::min(left + width, m_size); ++x)
			{
				m_pixels[static_cast<size_t>(y) * m_size + x] = color;
			}
		}
	}

	void Frame(uint32_t color)
	{
		Fill(0, 0, m_size, 1, color);
		Fill(0, m_size - 1, m_size, 1, color);
		Fill(0, 0, 1, m_size, color);
		Fill(m_size - 1, 0, 1, m_size, color);
	}

	Pixels Take() { return std::move(m_pixels); }

private:
	int m_size;
	Pixels m_pixels;
};

uint32_t Mix(uint32_t from, uint32_t to, double part)
{
	uint32_t result = 0xFF000000;
	for (int shift = 0; shift < 24; shift += 8)
	{
		const double a = (from >> shift) & 0xFF;
		const double b = (to >> shift) & 0xFF;
		result |= static_cast<uint32_t>(a + (b - a) * part + 0.5) << shift;
	}
	return result;
}

double Part(int64_t speed, int64_t fullSpeed)
{
	return fullSpeed <= 0 ? 0.0 : std::clamp(static_cast<double>(speed) / static_cast<double>(fullSpeed), 0.0, 1.0);
}

// Height or width of a speed; also a slow download is visible.
int Length(int64_t speed, int64_t fullSpeed, int space)
{
	const int length = static_cast<int>(Part(speed, fullSpeed) * space + 0.5);
	return speed > 0 ? std::max(length, 1) : 0;
}

// Digits out of seven bars like on a calculator: made of whole pixels, so they stay sharp in each size.
void DrawDigit(Canvas& canvas, char digit, int left, int top, int width, int height, int line, uint32_t color)
{
	//   0
	// 5   1
	//   6
	// 4   2
	//   3
	static constexpr uint8_t BARS[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
	const uint8_t bars = BARS[digit - '0'];
	const int middle = top + (height - line) / 2;
	const int right = left + width - line;
	const int upper = middle - top + line;
	const int lower = top + height - middle;

	if (bars & 0x01) canvas.Fill(left, top, width, line, color);
	if (bars & 0x02) canvas.Fill(right, top, line, upper, color);
	if (bars & 0x04) canvas.Fill(right, middle, line, lower, color);
	if (bars & 0x08) canvas.Fill(left, top + height - line, width, line, color);
	if (bars & 0x10) canvas.Fill(left, middle, line, lower, color);
	if (bars & 0x20) canvas.Fill(left, top, line, upper, color);
	if (bars & 0x40) canvas.Fill(left, middle, width, line, color);
}

void DrawNumber(Canvas& canvas, int size, int64_t speed, uint32_t color)
{
	const std::string text = FormatNumber(speed);
	const int digits = static_cast<int>(std::count_if(text.begin(), text.end(), [](char ch) { return ch != '.'; }));
	const int line = std::max(size / (digits > 2 ? 12 : 8), 1);
	const int gap = std::max(size / 12, 1);
	const int height = size * 13 / 16;
	const int top = (size - height) / 2;

	// the point is as wide as a line and "1" as two, the other digits share the rest
	const int points = static_cast<int>(std::count(text.begin(), text.end(), '.'));
	const int ones = static_cast<int>(std::count(text.begin(), text.end(), '1'));
	const int wide = digits - ones;
	const int fixed = (points + ones * 2) * line + (digits + points - 1) * gap;
	const int width = wide == 0 ? 0 : std::min((size - fixed) / wide, size * 7 / 16);

	int left = (size - fixed - width * wide) / 2;
	for (const char ch : text)
	{
		if (ch == '.')
		{
			canvas.Fill(left, top + height - line, line, line, color);
			left += line + gap;
		}
		else
		{
			const int digitWidth = ch == '1' ? line * 2 : width;
			DrawDigit(canvas, ch, left, top, digitWidth, height, line, color);
			if (ch == '1')
			{
				canvas.Fill(left, top + line, line, line, color); // otherwise "11" looks like two lines
			}
			left += digitWidth + gap;
		}
	}
}
}

std::string FormatNumber(int64_t speed)
{
	const double megabytes = static_cast<double>(std::max<int64_t>(speed, 0)) / 1024 / 1024;
	const int tenths = static_cast<int>(std::min(megabytes, 1000.0) * 10 + 0.5);
	if (tenths == 0)
	{
		return "0";
	}
	if (tenths < 100)
	{
		return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
	}
	return std::to_string(std::min(static_cast<int>(megabytes + 0.5), 999));
}

uint32_t PickColor(Color color, int64_t speed, int64_t fullSpeed)
{
	switch (color)
	{
		case Color::Green:
			return GREEN;
		case Color::Orange:
			return ORANGE;
		case Color::Blue:
			return BLUE;
		case Color::White:
			return WHITE;
		case Color::BySpeed:
			break;
	}
	const double part = Part(speed, fullSpeed);
	return part < 0.5 ? Mix(BLUE, GREEN, part * 2) : Mix(GREEN, ORANGE, part * 2 - 1);
}

Pixels Draw(const Settings& settings, int size, const std::vector<int64_t>& speeds, int64_t fullSpeed)
{
	Canvas canvas(size);
	const int64_t current = speeds.empty() ? 0 : speeds.back();
	const int inner = size - 2;

	switch (settings.style)
	{
		case Style::Graph:
			canvas.Frame(FRAME);
			for (int column = 0; column < inner && column < static_cast<int>(speeds.size()); ++column)
			{
				const int64_t speed = speeds[speeds.size() - 1 - column];
				const int height = Length(speed, fullSpeed, inner);
				canvas.Fill(size - 2 - column, size - 1 - height, 1, height, PickColor(settings.color, speed, fullSpeed));
			}
			break;

		case Style::Bar:
		{
			canvas.Frame(FRAME);
			const int height = Length(current, fullSpeed, inner);
			canvas.Fill(1, size - 1 - height, inner, height, PickColor(settings.color, current, fullSpeed));
			break;
		}

		case Style::Number:
			DrawNumber(canvas, size, current, PickColor(settings.color, current, fullSpeed));
			break;
	}
	return canvas.Take();
}
}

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

#ifndef SPEEDICON_H
#define SPEEDICON_H

#include <cstdint>
#include <string>
#include <vector>

/// Draws the download speed as a small icon for the Windows tray. Only pixels, nothing of Windows, so it can be tested
/// and looked at on each system.
namespace SpeedIcon
{
enum class Style
{
	Graph,
	Bar,
	Number
};

enum class Color
{
	BySpeed,
	Green,
	Orange,
	Blue,
	White
};

struct Settings
{
	Style style = Style::Graph;
	Color color = Color::BySpeed;
};

/// Pixels as 0xAARRGGBB, line by line from the top.
using Pixels = std::vector<uint32_t>;

/// "size" is the width and height in pixels: 16 on a screen with 100 %, 24 with 150 %, 32 with 200 %.
/// "speeds" are the last speeds in bytes per second, the newest at the end; the graph shows one per column.
/// "fullSpeed" is the speed limit or the highest speed so far, it fills the bar and the graph completely.
Pixels Draw(const Settings& settings, int size, const std::vector<int64_t>& speeds, int64_t fullSpeed);

/// The number on the icon in MB/s, at most three digits: "0", "0.4", "7.5", "36", "112", "999".
std::string FormatNumber(int64_t speed);

/// Color of a speed: blue if slow, green in the middle, orange at full speed.
uint32_t PickColor(Color color, int64_t speed, int64_t fullSpeed);
}

#endif

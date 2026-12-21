////////////////////////////////////////////////////////////////////////////////
//
// Copyright 2010 - 2017, Paul Beckingham, Federico Hernandez.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//
// http://www.opensource.org/licenses/mit-license.php
//
////////////////////////////////////////////////////////////////////////////////

#ifndef INCLUDED_LINE
#define INCLUDED_LINE

#include <string>
#include <utility>
#include <vector>
#include <Color.h>

// What a terminal shows a character in. fg and bg are kept as the SGR parameters
// that set them, so any color the input uses (16, 256, RGB) survives untouched.
struct Style
{
  std::string fg    {};
  std::string bg    {};
  unsigned    attrs {0};   // Bit n: SGR attribute n, 1 (bold) to 9 (strike)

  void sgr (const std::string&);       // Apply the parameters of one \033[...m
  void overlay (const Style&);         // Replace only what the other one sets
  std::string code () const;
  bool operator== (const Style&) const;
  bool operator!= (const Style& other) const { return ! (*this == other); }
};

// A line of input, split into visible text, which rules match against, and the
// style each byte of it arrived with, which rules overlay.
class Line
{
public:
  void read (const std::string&);
  const std::string& text () const { return _text; }

  void color (std::string::size_type, std::string::size_type, const Color&);
  void suppress ()         { _suppressed = true; }
  bool suppressed () const { return _suppressed; }

  std::string str ();

private:
  std::string transition (const Style&);

private:
  std::string         _raw        {};
  std::string         _text       {};
  std::string         _tail       {};   // Trailing \r
  std::vector <Style> _styles     {};   // One per byte of _text
  std::vector <std::pair <std::string::size_type, std::string>> _escapes {};
  bool                _touched    {false};
  bool                _suppressed {false};

  Style               _start      {};   // The input's style at the start of the line

  // These two outlive a line: a color may stay on across several.
  Style               _state      {};   // As the input left it
  Style               _terminal   {};   // As the output left it
};

#endif
////////////////////////////////////////////////////////////////////////////////

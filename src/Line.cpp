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

#include <cmake.h>
#include <Line.h>

////////////////////////////////////////////////////////////////////////////////
static std::vector <std::string> parameters (const std::string& input)
{
  std::vector <std::string> result {""};
  for (auto c : input)
    if (c == ';')
      result.push_back ("");
    else
      result.back () += c;

  return result;
}

////////////////////////////////////////////////////////////////////////////////
void Style::sgr (const std::string& input)
{
  auto params = parameters (input);
  for (unsigned int i = 0; i < params.size (); ++i)
  {
    const auto& p = params[i];

    // The colon form carries the whole color in one parameter: 38:2::r:g:b
    if (p.find (':') != std::string::npos)
    {
           if (p.compare (0, 3, "38:") == 0) fg = p;
      else if (p.compare (0, 3, "48:") == 0) bg = p;
      continue;
    }

    int n = 0;
    for (auto c : p)
      if (c >= '0' && c <= '9' && n < 1000)
        n = n * 10 + (c - '0');

    if (n == 0)
      *this = Style ();
    else if (n >= 1 && n <= 9)
      attrs |= 1u << n;
    else if (n == 21 || n == 22)
      attrs &= ~(1u << 1 | 1u << 2);
    else if (n == 25)
      attrs &= ~(1u << 5 | 1u << 6);
    else if (n == 23 || n == 24 || (n >= 27 && n <= 29))
      attrs &= ~(1u << (n - 20));
    else if (n == 38 || n == 48)
    {
      // 38;5;N or 38;2;R;G;B
      unsigned int extra = 0;
      if (i + 1 < params.size ())
        extra = params[i + 1] == "5" ? 2 : params[i + 1] == "2" ? 4 : 0;

      if (! extra || i + extra >= params.size ())
        return;

      auto value = p;
      for (unsigned int j = 1; j <= extra; ++j)
        value += ';' + params[i + j];

      (n == 38 ? fg : bg) = value;
      i += extra;
    }
    else if ((n >= 30 && n <= 37) || (n >= 90 && n <= 97))
      fg = p;
    else if ((n >= 40 && n <= 47) || (n >= 100 && n <= 107))
      bg = p;
    else if (n == 39)
      fg = "";
    else if (n == 49)
      bg = "";
  }
}

////////////////////////////////////////////////////////////////////////////////
// A foreground replaces only the foreground, a background only the background, so
// the two can mean different things. Attributes add up.
void Style::overlay (const Style& other)
{
  if (other.fg != "") fg = other.fg;
  if (other.bg != "") bg = other.bg;
  attrs |= other.attrs;
}

////////////////////////////////////////////////////////////////////////////////
std::string Style::code () const
{
  std::string params;
  for (int n = 1; n <= 9; ++n)
    if (attrs & (1u << n))
      params += (params != "" ? ";" : "") + std::to_string (n);

  if (fg != "") params += (params != "" ? ";" : "") + fg;
  if (bg != "") params += (params != "" ? ";" : "") + bg;

  return params != "" ? "\033[" + params + "m" : "";
}

////////////////////////////////////////////////////////////////////////////////
bool Style::operator== (const Style& other) const
{
  return fg == other.fg && bg == other.bg && attrs == other.attrs;
}

////////////////////////////////////////////////////////////////////////////////
// Length of the escape sequence at input[start], which is an ESC.
static std::string::size_type escapeLength (
  const std::string& input,
  std::string::size_type start)
{
  auto size = input.length ();
  auto i = start + 1;
  if (i >= size)
    return 1;

  // CSI: parameters, then a final byte in @ to ~.
  if (input[i] == '[')
  {
    for (++i; i < size; ++i)
      if (input[i] >= '@' && input[i] <= '~')
        return i + 1 - start;

    return size - start;
  }

  // OSC (titles, hyperlinks): up to BEL or ESC backslash.
  if (input[i] == ']')
  {
    for (++i; i < size; ++i)
    {
      if (input[i] == '\a')
        return i + 1 - start;
      if (input[i] == '\033' && i + 1 < size && input[i + 1] == '\\')
        return i + 2 - start;
    }

    return size - start;
  }

  // Others: intermediate bytes, then one more.
  while (i < size && input[i] >= ' ' && input[i] <= '/')
    ++i;

  return (i < size ? i + 1 : size) - start;
}

////////////////////////////////////////////////////////////////////////////////
void Line::read (const std::string& input)
{
  _raw = input;
  _text = _tail = "";
  _styles.clear ();
  _escapes.clear ();
  _touched = _suppressed = false;

  // A terminal's \r\n: '$' in a pattern should still find the end of the text.
  auto size = input.length ();
  if (size && input[size - 1] == '\r')
  {
    _tail = "\r";
    --size;
  }

  _start = _state;

  for (std::string::size_type i = 0; i < size; )
  {
    if (input[i] == '\033')
    {
      auto length = escapeLength (input, i);
      if (i + length > size)
        length = size - i;

      auto escape = input.substr (i, length);
      if (length > 2 && escape[1] == '[' && escape[length - 1] == 'm' &&
          escape.find_first_not_of ("0123456789;:", 2) == length - 1)
        _state.sgr (escape.substr (2, length - 3));
      else
        _escapes.push_back ({_text.length (), escape});

      i += length;
    }
    else
    {
      _text += input[i++];
      _styles.push_back (_state);
    }
  }
}

////////////////////////////////////////////////////////////////////////////////
void Line::color (
  std::string::size_type start,
  std::string::size_type end,
  const Color& color)
{
  // Color writes only SGR sequences, which Style reads.
  Style style;
  auto code = color.code ();
  std::string::size_type from = 0;
  while ((from = code.find ("\033[", from)) != std::string::npos)
  {
    auto to = code.find ('m', from);
    style.sgr (code.substr (from + 2, to - from - 2));
    from = to;
  }

  for (auto i = start; i < end && i < _styles.size (); ++i)
  {
    _styles[i].overlay (style);
    _touched = true;
  }
}

////////////////////////////////////////////////////////////////////////////////
std::string Line::transition (const Style& to)
{
  std::string result;
  if (_terminal != to)
  {
    if (_terminal != Style ())
      result = "\033[0m";

    result += to.code ();
    _terminal = to;
  }

  return result;
}

////////////////////////////////////////////////////////////////////////////////
// A line that no rule colored is written exactly as it was read.
std::string Line::str ()
{
  if (! _touched)
  {
    // Usually nothing: only a suppressed line leaves the output behind the input.
    auto out = transition (_start) + _raw;
    _terminal = _state;
    return out;
  }

  std::string out;
  auto escape = _escapes.begin ();
  for (std::string::size_type i = 0; i < _text.length (); ++i)
  {
    for (; escape != _escapes.end () && escape->first <= i; ++escape)
      out += escape->second;

    // Never change color inside a UTF-8 character.
    if ((_text[i] & 0xC0) != 0x80)
      out += transition (_styles[i]);

    out += _text[i];
  }

  for (; escape != _escapes.end (); ++escape)
    out += escape->second;

  return out + transition (_state) + _tail;
}

////////////////////////////////////////////////////////////////////////////////

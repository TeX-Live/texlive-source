#!/usr/bin/env texlua
--
-- Copyright (C) 2012-2026 Jiro Senju
--
-- This package is free software; you can redistribute it and/or modify
-- it under the terms of the GNU General Public License as published by
-- the Free Software Foundation; either version 2 of the License, or
-- any later version.
--
-- This package is distributed in the hope that it will be useful,
-- but WITHOUT ANY WARRANTY; without even the implied warranty of
-- MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
-- GNU General Public License for more details.
--
-- You should have received a copy of the GNU General Public License
-- along with this package.  If not, see <http://www.gnu.org/licenses/>.
--

-- Superimpose the hidden or covered `\hline` and `\vline` in a LaTeX
-- tabular / colortbl environment.
--
-- Reads a DVI, finds the rules between the markers (specials
-- "sirule BOL n" and "sirule EOL n") which dvisirule.sty embeds, and
-- draws them again at the end of the page, over the row colors.  The
-- markers are replaced by NOP.  Everything is done in a single pass by
-- texlua, without any external command.

local VERSION = "v3.1ctan"
local DATE = "2026/12/18"
local me = "dvisirule"

kpse.set_program_name("texlua")

local spack, sunpack = string.pack, string.unpack
local schar = string.char

-- DVI opcodes
local SET_RULE, PUT_RULE, NOP, BOP, EOP = 132, 137, 138, 139, 140
local PUSH, POP, RIGHT4, DOWN4 = 141, 142, 146, 160
local XXX1, XXX4, FNT_DEF1, FNT_DEF4 = 239, 242, 243, 246
local PRE, POST, POST_POST, DIR = 247, 248, 249, 255

-- the color for the rules drawn when no color special is in effect
local DEFCOLOR_BODY = "color push gray 0"
local DEFCOLOR = { raw = schar(XXX1, #DEFCOLOR_BODY) .. DEFCOLOR_BODY,
                   body = DEFCOLOR_BODY }
local POPCOLOR = schar(XXX1, 9) .. "color pop"
local ECOLOR = schar(XXX1, 10) .. "pdf:ecolor"

----------------------------------------------------------------------
-- messages and errors

local quiet, verbose = false, false

-- an error with the exit status, thrown by die() and caught in main()
local Failure = {}
Failure.__index = Failure
local function die(status, fmt, ...)
  error(setmetatable({ status = status, msg = fmt:format(...) }, Failure), 0)
end

local function warn(fmt, ...)
  if not quiet then
    io.stderr:write(me, ": warning: ", fmt:format(...), "\n")
  end
end

local function info(fmt, ...)
  if verbose then io.stderr:write(me, ": ", fmt:format(...), "\n") end
end

local USAGE = [[
dvisirule [option] in.dvi [out.dvi]
option:
	-h, --help
	   print this help and exit.
	-V, --version
	   print the version and exit.
	-q, --quiet
	   suppress the warnings.
	-v, --verbose
	   print the statistics, and the ignored options.
out.dvi defaults to in-si.dvi. in.dvi and out.dvi can be the same file.
The options of v2.x (-j, -t, -c, -s and -l, each takes a value) are
accepted and ignored.
Exit status: 0 success, 1 usage or input error, 2 processing error.
For details, refer to dvisirule.pdf.
]]

----------------------------------------------------------------------
-- command line

local function parse_args(args)
  local files, ignored = {}, {}
  local i, nomore = 1, false
  while i <= #args do
    local a = args[i]
    if nomore or a == "-" or not a:match("^%-") then
      files[#files + 1] = a
    elseif a == "--" then
      nomore = true
    elseif a == "-h" or a == "--help" then
      io.stdout:write(USAGE); os.exit(0)
    elseif a == "-V" or a == "--version" then
      io.stdout:write(me, " ", VERSION, " (", DATE, ")\n"); os.exit(0)
    elseif a == "-q" or a == "--quiet" then
      quiet = true
    elseif a == "-v" or a == "--verbose" then
      verbose = true
    elseif a:match("^%-[jtcsl]") then
      -- obsolete options of v2.x, with a value, attached or not
      local val = a:sub(3)
      if val == "" then
        i = i + 1
        val = args[i]
        if not val then die(1, "option %s requires an argument", a) end
      end
      ignored[#ignored + 1] = a:sub(1, 2) .. " " .. val
    else
      die(1, "unknown option %s", a)
    end
    i = i + 1
  end
  if #files < 1 or #files > 2 then die(1, "bad number of arguments") end
  return files, ignored
end

----------------------------------------------------------------------
-- font metrics, to know the width of the characters

local function slurp(path)
  local f, e = io.open(path, "rb")
  if not f then die(1, "%s", e) end
  local s = f:read("a")
  f:close()
  return s
end

-- exact TeX/dvitype scaling of a fix_word by the font size z
local function scaler(z)
  local alpha = 16
  while z >= 0x800000 do z = z // 2; alpha = alpha + alpha end
  local beta = 256 // alpha
  alpha = alpha * z
  return function(b0, b1, b2, b3)
    local sw = (((b3 * z) // 256 + b2 * z) // 256 + b1 * z) // beta
    if b0 == 255 then sw = sw - alpha end
    return sw
  end
end

local tfm_cache = {}

-- returns a function (char code -> width in DVI units)
local function load_metric(name, size)
  local t = tfm_cache[name]
  if not t then
    local path = kpse.find_file(name, "tfm")
    if not path then die(2, "font metric %s.tfm is not found", name) end
    t = slurp(path)
    tfm_cache[name] = t
  end
  local sc = scaler(size)
  local id = sunpack(">I2", t, 1)
  if id == 11 or id == 9 then
    -- JFM of pTeX/upTeX: the width depends on the char_type
    warn("%s is a Japanese font. Japanese support is experimental", name)
    local nt, _, lh, bc, ec = sunpack(">I2I2I2I2I2", t, 3)
    local ct, p = {}, 28 + 4 * lh
    for i = 0, nt - 1 do
      local b0, b1, b2, b3 = sunpack("BBBB", t, p + 4 * i + 1)
      ct[b0 * 256 + b1 + b2 * 65536] = b3 -- upTeX has 24 bits code
    end
    local ci = p + 4 * nt
    local wt = ci + 4 * (ec - bc + 1)
    local tw = {}
    for ty = bc, ec do
      local wi = t:byte(ci + 4 * (ty - bc) + 1)
      tw[ty] = sc(sunpack("BBBB", t, wt + 4 * wi + 1))
    end
    return function(c) return tw[ct[c] or 0] end
  end
  local _, lh, bc, ec = sunpack(">I2I2I2I2", t, 1)
  local ci = 24 + 4 * lh
  local wt = ci + 4 * (ec - bc + 1)
  local w = {}
  for c = bc, ec do
    local wi = t:byte(ci + 4 * (c - bc) + 1)
    if wi > 0 then w[c] = sc(sunpack("BBBB", t, wt + 4 * wi + 1)) end
  end
  return function(c) return w[c] end
end

----------------------------------------------------------------------
-- the DVI rewriter

local function move(op, val)
  if val == 0 then return "" end
  return schar(op) .. spack(">i4", val)
end

-- descending order of the color special, as v2.x did.
-- the rules in the same color keep their order of appearance.
local function color_order(a, b)
  if a.color.body ~= b.color.body then return a.color.body > b.color.body end
  return a.seq < b.seq
end

-- the instructions appended at the end of the page
local function overlay(rules, h, v)
  table.sort(rules, color_order)
  local s = { schar(PUSH), move(RIGHT4, -h), move(DOWN4, -v) }
  for _, r in ipairs(rules) do
    local c = r.color
    s[#s + 1] = schar(PUSH) .. move(RIGHT4, r.h) .. move(DOWN4, r.v)
      .. c.raw .. schar(PUT_RULE) .. r.ab
      .. (c.body:sub(1, 10) == "pdf:bcolor" and ECOLOR or POPCOLOR)
      .. schar(POP)
  end
  s[#s + 1] = schar(POP)
  return table.concat(s)
end

-- returns the new DVI as a string, or nil when there is no marker
local function rewrite(d)
  local n = #d
  if n < 15 or d:byte(1) ~= PRE or d:byte(2) ~= 2 then
    die(2, "not a DVI file")
  end

  local out, outlen = {}, 0
  local done = 1 -- d[1 .. done-1] is already handled
  local function flush(upto) -- copy d[done .. upto] as is
    if upto >= done then
      out[#out + 1] = d:sub(done, upto)
      outlen = outlen + upto - done + 1
    end
  end
  local function put(s) out[#out + 1] = s; outlen = outlen + #s end

  local fonts, f = {}, nil
  local h, v, w, x, y, z = 0, 0, 0, 0, 0, 0
  local stack = {}
  local colors = {} -- carried across pages
  local depth, dir = 0, 0
  local page, prev_bop = 0, -1
  local rules = {}
  local nmarkers, nrules, npages_si = 0, 0, 0
  local p = 15 + d:byte(15) + 1 -- after the preamble

  local function uarg(k, q) return sunpack(">I" .. k, d, q) end
  local function sarg(k, q) return sunpack(">i" .. k, d, q) end
  local function width(c)
    if not f then die(2, "character without a font at page %d", page) end
    if not f.width then f.width = load_metric(f.name, f.size) end
    local wd = f.width(c)
    if not wd then
      if not f.warned then
        warn("character %d is not in font %s", c, f.name)
        f.warned = true
      end
      wd = 0
    end
    return wd
  end
  local function fnt_def(k, q)
    local num, q2 = uarg(k, q)
    local _, size, _, a, l, q3 = sunpack(">I4I4I4BB", d, q2)
    if not fonts[num] then
      fonts[num] = { name = d:sub(q3 + a, q3 + a + l - 1), size = size }
    end
    return q3 + a + l
  end
  local function special(q, len, body)
    if body:find("sirule BOL", 1, true) then
      depth = depth + 1
    elseif body:find("sirule EOL", 1, true) then
      if depth > 0 then depth = depth - 1 end
    else
      if body:find("color push", 1, true)
        or body:find("pdf:bcolor", 1, true) then
        colors[#colors + 1] = { raw = d:sub(q, q + len - 1), body = body }
      elseif body:find("color pop", 1, true)
        or body:find("pdf:ecolor", 1, true) then
        colors[#colors] = nil
      end
      return
    end
    -- replace the marker by NOP
    flush(q - 1)
    put(string.rep(schar(NOP), len))
    done = q + len
    nmarkers = nmarkers + 1
  end

  while true do
    if p > n then die(2, "unexpected end of file") end
    local op = d:byte(p)
    local q = p + 1
    if op < 128 then h = h + width(op); p = q
    elseif op <= 131 then local c; c, p = uarg(op - 127, q); h = h + width(c)
    elseif op == SET_RULE or op == PUT_RULE then
      local _, b = sunpack(">i4i4", d, q)
      if depth > 0 then
        if dir ~= 0 then
          die(2, "vertical writing (pTeX) is not supported yet, page %d",
              page)
        end
        rules[#rules + 1] = { h = h, v = v, ab = d:sub(q, q + 7),
                              color = colors[#colors] or DEFCOLOR,
                              seq = #rules + 1 }
      end
      if op == SET_RULE then h = h + b end
      p = q + 8
    elseif op <= 136 then p = q + (op - 132) -- put1..put4
    elseif op == NOP then p = q
    elseif op == BOP then
      page = page + 1
      h, v, w, x, y, z = 0, 0, 0, 0, 0, 0
      stack, rules, depth, dir = {}, {}, 0, 0
      -- the pointer to the previous bop changes
      flush(p + 40)
      local bop = outlen - 41
      put(spack(">i4", prev_bop))
      prev_bop = bop
      done = p + 45
      p = p + 45
    elseif op == EOP then
      if #stack ~= 0 then die(2, "push/pop mismatch at page %d", page) end
      if depth ~= 0 then warn("unbalanced markers at page %d", page) end
      if #rules > 0 then
        flush(p - 1)
        put(overlay(rules, h, v))
        done = p
        nrules = nrules + #rules
        npages_si = npages_si + 1
      end
      p = q
    elseif op == PUSH then stack[#stack + 1] = { h, v, w, x, y, z }; p = q
    elseif op == POP then
      local s = table.remove(stack)
      if not s then die(2, "stack underflow at page %d", page) end
      h, v, w, x, y, z = s[1], s[2], s[3], s[4], s[5], s[6]
      p = q
    elseif op <= 146 then local b; b, p = sarg(op - 142, q); h = h + b
    elseif op == 147 then h = h + w; p = q
    elseif op <= 151 then w, p = sarg(op - 147, q); h = h + w
    elseif op == 152 then h = h + x; p = q
    elseif op <= 156 then x, p = sarg(op - 152, q); h = h + x
    elseif op <= 160 then local b; b, p = sarg(op - 156, q); v = v + b
    elseif op == 161 then v = v + y; p = q
    elseif op <= 165 then y, p = sarg(op - 161, q); v = v + y
    elseif op == 166 then v = v + z; p = q
    elseif op <= 170 then z, p = sarg(op - 166, q); v = v + z
    elseif op <= 234 then f = fonts[op - 171]; p = q
    elseif op <= 238 then local k; k, p = uarg(op - 234, q); f = fonts[k]
    elseif op <= XXX4 then
      local k, q2 = uarg(op - 238, q)
      if q2 + k - 1 > n then die(2, "unexpected end of file") end
      special(p, q2 + k - p, d:sub(q2, q2 + k - 1))
      p = q2 + k
    elseif op <= FNT_DEF4 then p = fnt_def(op - 242, q)
    elseif op == DIR then dir = d:byte(q); p = q + 1
    elseif op == POST then break
    else die(2, "unknown opcode %d at offset %d", op, p - 1) end
  end

  if nmarkers == 0 then return nil end

  -- postamble: post p[4] num[4] den[4] mag[4] l[4] u[4] s[2] t[2]
  flush(p - 1)
  local post = outlen
  local s = sunpack(">I2", d, p + 25)
  if npages_si > 0 and s < 2 then s = 2 end -- the depth of the overlay
  put(schar(POST) .. spack(">i4", prev_bop) .. d:sub(p + 5, p + 24)
      .. spack(">I2", s) .. d:sub(p + 27, p + 28))
  done = p + 29
  p = p + 29
  while true do
    local op = d:byte(p)
    if op == NOP then p = p + 1
    elseif op and op >= FNT_DEF1 and op <= FNT_DEF4 then
      p = fnt_def(op - 242, p + 1)
    elseif op == POST_POST then break
    else die(2, "broken postamble at offset %d", p - 1) end
  end
  flush(p - 1)
  put(schar(POST_POST) .. spack(">i4", post))
  done = p + 5
  flush(n)

  info("%d pages, %d markers, %d rules re-drawn in %d pages",
       page, nmarkers, nrules, npages_si)
  return table.concat(out)
end

----------------------------------------------------------------------

local function write_file(path, data)
  -- write to a temporary file, then replace, never leave a broken file
  local tmp = path .. ".dvisirule-tmp"
  local fh, e = io.open(tmp, "wb")
  if not fh then die(2, "%s", e) end
  local ok, e2 = fh:write(data)
  fh:close()
  if not ok then os.remove(tmp); die(2, "%s: %s", tmp, e2) end
  if os.type == "windows" then os.remove(path) end -- rename never overwrites
  local ok2, e3 = os.rename(tmp, path)
  if not ok2 then os.remove(tmp); die(2, "%s", e3) end
end

local function main(args)
  local files, ignored = parse_args(args)
  for _, o in ipairs(ignored) do info("ignored the option %s", o) end
  local input = files[1]
  local output = files[2] or (input:gsub("%.dvi$", "") .. "-si.dvi")
  if not lfs.isfile(input) then die(1, "No %s", input) end
  local d = slurp(input)
  local ok, res = pcall(rewrite, d)
  if not ok then
    if getmetatable(res) == Failure then
      res.msg = input .. ": " .. res.msg
      error(res, 0)
    end
    local msg = tostring(res)
    if msg:find("data string too short", 1, true) then
      msg = "unexpected end of file"
    end
    die(2, "%s: %s", input, msg)
  end
  if not res then
    info("no marker in %s", input)
    res = d
  end
  write_file(output, res)
end

local ok, e = pcall(main, arg)
if not ok then
  if getmetatable(e) == Failure then
    io.stderr:write(me, ": ", e.msg, "\n")
    if e.status == 1 and e.msg:match("argument") or
       e.msg:match("^unknown option") then
      io.stderr:write(USAGE)
    end
    os.exit(e.status)
  end
  io.stderr:write(me, ": ", tostring(e), "\n")
  os.exit(2)
end
os.exit(0)

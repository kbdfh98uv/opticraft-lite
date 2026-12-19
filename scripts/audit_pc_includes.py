#!/usr/bin/env python3
"""Audit active project-owned quoted includes in a Windows/Linux PC source build."""
from __future__ import annotations
import argparse, ast, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"')
DIRECTIVE = re.compile(r'^\s*#\s*(if|ifdef|ifndef|elif|else|endif|define|undef)\b(.*)$')
DEFINED = re.compile(r'\bdefined\s*(?:\(\s*([A-Za-z_]\w*)\s*\)|([A-Za-z_]\w*))')
TOKEN = re.compile(r'\b[A-Za-z_]\w*\b')

def macros_for(platform, profile, arch):
    legacy, p3 = profile in ("legacy", "pentium3"), profile == "pentium3"
    values = {
        "PLATFORM_PC":1, "PLATFORM_PS2":0, "PLATFORM_WII":0, "PLATFORM_3DS":0, "PLATFORM_PSP":0,
        "PLATFORM_PC_LEGACY":int(legacy), "PC_LEGACY_PENTIUM3_BUILD":int(p3),
        "PLATFORM_PC_PENTIUM3":int(p3), "PLATFORM_HAS_LIMITED_MEMORY":int(p3),
        "PLATFORM_BOUNDED_DECODED_TEXTURE_CACHE":int(legacy),
        "PLATFORM_MSAUTH":1, "PLATFORM_CONSOLE_LOW":0, "PLATFORM_BOUNDED_WORLD":0,
        "PLATFORM_HAS_SLOW_STORAGE":0, "MC_LOG_LEVEL":0, "GLFW_INCLUDE_NONE":1,
        "NOMINMAX":1, "WIN32_LEAN_AND_MEAN":1, "__cplusplus":201703,
        # These symbols are intentionally undefined in every desktop build.
        "PS2_PLATFORM":0, "WII_PLATFORM":0, "CTR_PLATFORM":0, "PSP_PLATFORM":0,
        "PS2_OPTIMIZATION_VALIDATION":0, "_M_IX86":0, "_MSC_VER":0, "__clang__":0,
        "__APPLE__":0,
    }
    defined = {
        "PLATFORM_PC", "PLATFORM_PS2", "PLATFORM_WII", "PLATFORM_3DS", "PLATFORM_PSP",
        "PLATFORM_PC_LEGACY", "PC_LEGACY_PENTIUM3_BUILD", "PLATFORM_PC_PENTIUM3",
        "PLATFORM_HAS_LIMITED_MEMORY", "PLATFORM_BOUNDED_DECODED_TEXTURE_CACHE",
        "PLATFORM_MSAUTH", "PLATFORM_CONSOLE_LOW", "PLATFORM_BOUNDED_WORLD",
        "PLATFORM_HAS_SLOW_STORAGE", "MC_LOG_LEVEL", "GLFW_INCLUDE_NONE",
        "NOMINMAX", "WIN32_LEAN_AND_MEAN", "__cplusplus",
    }
    if legacy:
        values["PC_LEGACY_BUILD"] = 1
        defined.add("PC_LEGACY_BUILD")
    else:
        values["PC_LEGACY_BUILD"] = 0
    if platform == "windows":
        values.update({"MC_WIN32":1,"_WIN32":1,"__MINGW32__":1,"__GNUC__":16,"__GNUC_MINOR__":2,
                       "MC_LINUX":0,"__linux__":0,"__unix__":0})
        defined.update({"MC_WIN32","_WIN32","__MINGW32__","__GNUC__","__GNUC_MINOR__"})
    else:
        values.update({"MC_LINUX":1,"__linux__":1,"__unix__":1,"__GNUC__":14,"__GNUC_MINOR__":2,
                       "MC_WIN32":0,"_WIN32":0,"__MINGW32__":0})
        defined.update({"MC_LINUX","__linux__","__unix__","__GNUC__","__GNUC_MINOR__"})
    if arch == "x86":
        values.update({"__i386__":1,"__x86_64__":0,"__SIZEOF_POINTER__":4,"_WIN64":0,"__MINGW64__":0})
        defined.update({"__i386__","__SIZEOF_POINTER__"})
    else:
        values.update({"__i386__":0,"__x86_64__":1,"__SIZEOF_POINTER__":8,
                       "_WIN64":int(platform=="windows"),"__MINGW64__":int(platform=="windows")})
        defined.update({"__x86_64__","__SIZEOF_POINTER__"})
        if platform == "windows": defined.update({"_WIN64","__MINGW64__"})
    # GCC target feature macros: Pentium III has SSE1 but no SSE2/AVX.
    # A zero value represents an absent macro without marking it as defined.
    values.update({"__SSE__":0, "__SSE2__":0, "__AVX__":0, "__AVX2__":0})
    if arch == "x86" and p3:
        values["__SSE__"] = 1
        defined.add("__SSE__")
    elif arch in ("x86", "x64"):
        values.update({"__SSE__":1,"__SSE2__":1})
        defined.update({"__SSE__","__SSE2__"})
    return values, defined

def ev(n):
    if isinstance(n,ast.Expression): return ev(n.body)
    if isinstance(n,ast.Constant) and isinstance(n.value,(bool,int)): return n.value
    if isinstance(n,ast.UnaryOp):
        v=ev(n.operand)
        if isinstance(n.op,ast.Not): return not bool(v)
        if isinstance(n.op,ast.Invert): return ~int(v)
        if isinstance(n.op,ast.USub): return -int(v)
        if isinstance(n.op,ast.UAdd): return int(v)
    if isinstance(n,ast.BoolOp):
        v=[bool(ev(x)) for x in n.values]
        return all(v) if isinstance(n.op,ast.And) else any(v)
    if isinstance(n,ast.BinOp):
        a,b=ev(n.left),ev(n.right)
        funcs={ast.BitAnd:lambda:int(a)&int(b),ast.BitOr:lambda:int(a)|int(b),
               ast.BitXor:lambda:int(a)^int(b),ast.LShift:lambda:int(a)<<int(b),
               ast.RShift:lambda:int(a)>>int(b),ast.Add:lambda:int(a)+int(b),
               ast.Sub:lambda:int(a)-int(b),ast.Mult:lambda:int(a)*int(b),
               ast.Mod:lambda:int(a)%int(b),ast.Div:lambda:int(a)//int(b),
               ast.FloorDiv:lambda:int(a)//int(b)}
        for t,fn in funcs.items():
            if isinstance(n.op,t): return fn()
    if isinstance(n,ast.Compare):
        a=ev(n.left)
        for op,rnode in zip(n.ops,n.comparators):
            b=ev(rnode)
            if isinstance(op,ast.Eq): ok=a==b
            elif isinstance(op,ast.NotEq): ok=a!=b
            elif isinstance(op,ast.Lt): ok=a<b
            elif isinstance(op,ast.LtE): ok=a<=b
            elif isinstance(op,ast.Gt): ok=a>b
            elif isinstance(op,ast.GtE): ok=a>=b
            else: raise ValueError("unsupported comparison")
            if not ok:return False
            a=b
        return True
    raise ValueError("unsupported expression")

def eval_cond(kind,text,values,defined):
    text=text.split("//",1)[0].strip()
    if kind in ("ifdef","ifndef"):
        name=text.split()[0] if text else ""
        if name not in values:return None
        result=name in defined
        return result if kind=="ifdef" or result is None else not result
    text=DEFINED.sub(lambda m:"1" if (m.group(1) or m.group(2)) in defined else "0",text)
    text=text.replace("&&"," and ").replace("||"," or ")
    text=re.sub(r"!(?!=)"," not ",text)
    text=re.sub(r'\b(0[xX][0-9a-fA-F]+|[0-9]+)(?:[uUlL]+)\b',r'\1',text)
    unknown=False
    def expand(m):
        nonlocal unknown
        w=m.group(0)
        if w in ("and","or","not"):return w
        if w not in values:unknown=True;return "0"
        return str(values[w])
    text=TOKEN.sub(expand,text)
    if unknown:return None
    try:return bool(ev(ast.parse(text,mode="eval")))
    except (SyntaxError,ValueError,TypeError,ZeroDivisionError):return None

def scan(path,values,defined):
    active=True;stack=[]
    for lineno,line in enumerate(path.read_text(encoding="utf-8",errors="replace").splitlines(),1):
        d=DIRECTIVE.match(line)
        if d:
            kind,expr=d.group(1),d.group(2).strip()
            if kind in ("if","ifdef","ifndef"):
                v=eval_cond(kind,expr,values,defined)
                stack.append({"parent":active,"taken":v is True})
                active=active and v is not False
            elif kind=="elif" and stack:
                frame=stack[-1]
                if frame["taken"]:active=False
                else:
                    v=eval_cond("if",expr,values,defined)
                    active=frame["parent"] and v is not False
                    if v is True:frame["taken"]=True
            elif kind=="else" and stack:
                frame=stack[-1];active=frame["parent"] and not frame["taken"];frame["taken"]=True
            elif kind=="endif" and stack:active=stack.pop()["parent"]
            elif kind=="define" and active:
                parts=expr.split(None,1)
                if parts and "(" not in parts[0]:
                    name=parts[0];raw=parts[1].strip() if len(parts)>1 else "1"
                    try:values[name]=int(raw.rstrip("uUlL"),0)
                    except ValueError:values.pop(name,None)
                    defined.add(name)
            elif kind=="undef" and active:
                name=expr.split()[0] if expr else "";values.pop(name,None);defined.discard(name)
            continue
        if active:
            m=INCLUDE.match(line)
            if m:yield lineno,m.group(1)

def roots():
    paths=[ROOT,ROOT/"src",ROOT/"src/pc",ROOT/"src/net/minecraft/src",ROOT/"external",
           ROOT/"external/stb",ROOT/"external/glad/include",ROOT/"external/zlib",
           ROOT/"external/zlib/contrib/minizip",ROOT/"external/glfw/include",
           ROOT/"external/SDL3/include",ROOT/"external/openal-soft/include",
           ROOT/"external/mbedtls/include"]
    return [p for p in paths if p.is_dir()]

def resolve(source,name,inc_roots):
    q=(source.parent/name).resolve()
    if q.is_file():return q
    for root in inc_roots:
        q=(root/name).resolve()
        if q.is_file():return q
    return None

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--platform",choices=("windows","linux"),required=True)
    ap.add_argument("--profile",choices=("standard","legacy","pentium3"),default="standard")
    ap.add_argument("--arch",choices=("x86","x64"),default="x64")
    a=ap.parse_args()
    values,defined=macros_for(a.platform,a.profile,a.arch)
    inc_roots=roots();missing=[];checked=0
    for source in (ROOT/"src").rglob("*"):
        if not source.is_file() or source.suffix.lower() not in {".c",".cc",".cpp",".cxx",".h",".hh",".hpp"}:continue
        rel = source.relative_to(ROOT).as_posix()
        # SourceSelection removes the other host's native filesystem code.
        if a.platform == "windows" and rel.startswith("src/pc/linux/"): continue
        if a.platform == "linux" and rel.startswith("src/pc/win32/"): continue
        for lineno,name in scan(source,values.copy(),defined.copy()):
            checked+=1
            if resolve(source,name,inc_roots) is None:missing.append((source.relative_to(ROOT).as_posix(),lineno,name))
    if missing:
        for path,line,name in missing:print(f"{path}:{line}: missing quoted include: {name}",file=sys.stderr)
        print(f"PC include audit failed: {len(missing)} missing of {checked} active quoted includes.",file=sys.stderr)
        return 1
    print(f"PC include audit passed: {checked} active quoted includes resolved ({a.platform}/{a.profile}/{a.arch}).")
    return 0
if __name__=="__main__":raise SystemExit(main())

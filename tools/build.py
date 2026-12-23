"""Build the game for Windows: build.py [OUTPUT] makes centurion.exe, in the folder above tools.

It needs GCC for Windows (MinGW-w64) with SDL3, in PATH or in C:/msys64/ucrt64/bin. SDL3 becomes a part of the program;
sdl/letters.c stands in for libiconv, another library that it wants."""
import glob, os, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
import icon

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); WORK = os.path.join(HERE, 'build')
GCC_FOLDER = 'C:/msys64/ucrt64/bin'
FLAGS = ['-std=c11', '-O1', '-fwrapv', '-Wall', '-Wextra', '-Werror']
LIBRARIES = ['-lSDL3', '-lm'] + ['-l' + n for n in 'kernel32 user32 gdi32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32 dinput8'.split()]


def others_first():
    """Whatever else runs on this PC is more important than this script and all that it starts."""
    if os.name == 'nt':
        import ctypes; k = ctypes.windll.kernel32; k.GetCurrentProcess.restype = ctypes.c_void_p; k.SetPriorityClass(ctypes.c_void_p(k.GetCurrentProcess()), subprocess.BELOW_NORMAL_PRIORITY_CLASS)


def compiler():
    """The path of GCC, and the environment that it needs"""
    env = dict(os.environ)
    if not shutil.which('gcc'): env['PATH'] = GCC_FOLDER + os.pathsep + env['PATH']
    found = shutil.which('gcc', path=env['PATH'])
    if not found: sys.exit('There is no GCC in PATH or in ' + GCC_FOLDER)
    return found, env


def compile_all(folders, folder, flags=(), special={}):
    """Compile all C files of these folders into another one, some of them with special flags; returns the object files"""
    os.makedirs(folder, exist_ok=True); gcc, env = compiler()

    def one(source):
        output = os.path.join(folder, os.path.relpath(source, HERE).replace(os.sep, '_')[:-2] + '.o')
        if subprocess.run([gcc, *FLAGS, *flags, *special.get(os.path.relpath(source, HERE).replace(os.sep, '/'), ()), '-c', source, '-o', output], env=env).returncode: sys.exit('%s cannot be built' % source)
        return output

    sources = [s for f in folders for s in ([os.path.join(HERE, f)] if f.endswith('.c') else sorted(glob.glob(os.path.join(HERE, f, '*.c'))))]
    with ThreadPoolExecutor(max(1, min(6, (os.cpu_count() or 2) // 2))) as pool: return list(pool.map(one, sources))


# Without this, Windows shows message boxes as they were in 1995.
MANIFEST = '''<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
<trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges><requestedExecutionLevel level="asInvoker"/></requestedPrivileges></security></trustInfo>
<dependency><dependentAssembly><assemblyIdentity type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0" processorArchitecture="*" publicKeyToken="6595b64144ccf1df" language="*"/></dependentAssembly></dependency>
</assembly>'''


def windows_object():
    """The icon and the manifest as an object file. Windows shows the icon for the program, and SDL also takes it for the window."""
    folder = WORK; os.makedirs(folder, exist_ok=True); gcc, env = compiler(); icon.make(os.path.join(folder, 'icon.ico'))
    for name, text in ('manifest.xml', MANIFEST), ('windows.rc', '1 ICON "icon.ico"\n1 24 "manifest.xml"\n'):
        with open(os.path.join(folder, name), 'w') as f: f.write(text)
    subprocess.run([os.path.join(os.path.dirname(gcc), 'windres.exe'), 'windows.rc', 'windows.o'], cwd=folder, env=env, check=True)
    return os.path.join(folder, 'windows.o')


def link(objects, output, flags=()):
    gcc, env = compiler(); subprocess.run([gcc, *objects, '-static', *flags, '-o', output], env=env, check=True)


if __name__ == '__main__':
    others_first(); began = time.time(); output = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'centurion.exe')
    link([*compile_all(['game', 'lowlevel', 'drivers', 'chips', 'sdl'], WORK), windows_object()], output, ['-mwindows', *LIBRARIES])
    print('%s, %d KB, %.0f s' % (output, os.path.getsize(output) // 1024, time.time() - began))

# Compile javalib/ -> romfs/classes.jar (et test/ -> dist/test.jar avec l'option --test)
import os, shutil, subprocess, sys, tempfile, zipfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def sources(d):
    return [os.path.join(p, f) for p, _, fs in os.walk(d) for f in fs if f.endswith(".java")]

def javac(out, src, boot):
    lst = os.path.join(out, "src.txt")
    open(lst, "w").write("\n".join('"%s"' % s.replace("\\", "/") for s in src))
    r = subprocess.run(["javac", "-g:none", "-nowarn", "-Xlint:-options", "-encoding", "UTF-8", "-source", "8", "-target", "8",
                        "-bootclasspath", boot, "-XDignore.symbol.file", "-proc:none", "-d", out, "@" + lst])
    os.remove(lst)
    if r.returncode: sys.exit("javac a echoue")

def pack(d, jar, manifest=None, extra=()):
    os.makedirs(os.path.dirname(jar), exist_ok=True)
    with zipfile.ZipFile(jar, "w", zipfile.ZIP_DEFLATED) as z:
        if manifest: z.writestr("META-INF/MANIFEST.MF", manifest)
        for p, _, fs in os.walk(d):
            for f in sorted(fs):
                q = os.path.join(p, f); z.write(q, os.path.relpath(q, d).replace("\\", "/"))
        for path, name in extra: z.write(path, name)

t = tempfile.mkdtemp(); lib = os.path.join(R, "romfs", "classes.jar")
try:
    empty = os.path.join(t, "vide"); os.mkdir(empty); out = os.path.join(t, "lib"); os.mkdir(out)
    javac(out, sources(os.path.join(R, "javalib")), empty)
    pack(out, lib); print("classes.jar :", os.path.getsize(lib) // 1024, "Ko")
    if "--test" in sys.argv:
        o2 = os.path.join(t, "test"); os.mkdir(o2)
        javac(o2, sources(os.path.join(R, "test")), lib)
        pack(o2, os.path.join(R, "dist", "demo.jar"),
             "Manifest-Version: 1.0\r\nMIDlet-Name: JGL Demo\r\nMIDlet-Version: 1.0\r\nMIDlet-Vendor: JGL\r\nMIDlet-1: JGL Demo, /icon.png, demo.Demo\r\nMicroEdition-Configuration: CLDC-1.1\r\nMicroEdition-Profile: MIDP-2.0\r\n",
             [(os.path.join(R, "test", "icon.png"), "icon.png")] + [(os.path.join(R, "test", p), p) for p in ("photo.jpg", "photop.jpg")])
        print("dist/demo.jar")
finally:
    shutil.rmtree(t)

"""Stage the inputs of the CHRMTM.DLL (Modem to Modem 1.0, The Major BBS 6.x / Worldgroup DOS) build in obj/ and ref/.

The sources come from SRC/.  Compiler options are those of the Major BBS 6.2 SDK's MAKDLL.CFG, link options those of
its link step.  Every other input is a genuine vendor file that DOS reads from the build kit (K:, see dos.py).
"""
import io, zipfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ, REF = HERE / 'SRC', HERE / 'obj', HERE / 'ref'
FOLDER = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Modem To Modem')
ARCHIVE = FOLDER / 'Modem To Modem 1.0 DOS [fc935d].zip'
REPACK = FOLDER / 'Modem To Modem 1.0 DOS [14a8b5].zip'  # later package with the same DLL; only compared
DLL, MSGFILE = 'CHRMTM.DLL', 'CHRMTM.MSG'
SHA = 'c13aeb0d20cd916352e59b6605031d09241e8595e5528ee302dab0f8e8e2e4f5'
OBJECTS = ['CHRMTM']
CFG = ['-2 -P-c -d -mh! -h -Tt', '-O -DTSC_C -DPHARLAP -K -c', '-O -Ob -Oe -Os -k- -Ol -Op',
       '-weas -wpin -wamb -wamp -wdef -wnod -w-pro', '-wstv -wuse -wcln -wsig -wucp -g255',
       r'-I.;K:\BBSV6\SRC;K:\BC31\INCLUDE;K:\RUN286\INC']
START = r'K:\RUN286\BC3\LIB\C0PHDLL'
LIBS = [r'K:\RUN286\BC3\LIB\PHAPI', r'K:\BBSV6\DLIB\GALIMP', r'K:\BBSV6\DLIB\GSBLIMP']


def member(name, archive=ARCHIVE):
    """One file of the inner CHRMTM.ZIP, straight from the release archive (read only)."""
    with zipfile.ZipFile(archive) as outer, zipfile.ZipFile(io.BytesIO(outer.read('CHRMTM.ZIP'))) as inner:
        return inner.read(name)


def put(name, lines):
    (OBJ / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    """Fill ref/ and obj/: the original, sources with DOS line ends, the release's message file, batch files."""
    REF.mkdir(exist_ok=True)
    original = member(DLL)
    assert sha256(original).hexdigest() == SHA, 'not the DLL of 1996-01-16'
    (REF / DLL).write_bytes(original)
    (OBJ / MSGFILE).write_bytes(member(MSGFILE))         # BBSMSX makes the message numbers, CHRMTM.H, of it
    for f in SRC.iterdir(): (OBJ / f.name).write_bytes(f.read_bytes().replace(b'\n', b'\r\n'))
    put('CC.CFG', CFG)
    put('BUILD.LNK', [START + ' +'] + [o + ' +' for o in OBJECTS[:-1]] + [
        OBJECTS[-1], DLL, 'CHRMTM.MAP', ' '.join(LIBS) + ' /Twd /s /n', 'CHRMTM.DEF'])
    put('RUN.BAT', ['@echo off', r'path k:\bc31\bin', r'k:\bbsv6\bbsmsx CHRMTM > MSX.LOG'] +
        [f'bcc +CC.CFG {o}.C > {o}.LOG' for o in OBJECTS] +
        ['tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done', 'echo ok > LINK.OK', ':done', 'exit'])

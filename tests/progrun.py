"""progrun.py - runs the program of a test (natively, or in Wine through xvfb-run) as subprocess.run does, but in a
process group of its own: when it does not end in time, the whole group is stopped - xvfb-run, Wine and the
program. subprocess.run only kills the process it started, so a program of Wine that looped (d_odbc1 without its
ODBC driver: Do Until rs.EOF with On Error Resume Next loops in VB6 too) went on running at 100% CPU for days.
Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later."""
import os
import signal
import subprocess


def kill_group(p):
    """stops the process p started and every process of its group"""
    if os.name == 'nt':
        p.kill()
        return
    try:
        os.killpg(p.pid, signal.SIGKILL)
    except OSError:
        try:
            p.kill()
        except OSError:
            pass


WINE_D3D = '*d3d11,*dxgi,*d3d9=b'


def run_prog(cmd, timeout, capture_output=False, text=False, **kw):
    """subprocess.run(cmd, timeout=...): a CompletedProcess; when the program did not end in timeout seconds its group
    is stopped and the result has timed_out = True, returncode 124 and a line in stderr"""
    if capture_output:
        kw['stdout'] = kw['stderr'] = subprocess.PIPE
    if 'wine' in cmd:
        # Wine's own Direct3D for the program (wined3d, OpenGL of the X server): a DXVK installed in the prefix sets
        # "*d3d9" / "*d3d11" / "*dxgi" = native in its registry, which WINEDLLOVERRIDES=d3d11=b does not undo (only
        # the "*" form does). Qt 5's windows plugin opens d3d9 at the first window of every program (the GPU of
        # QTBUG-50371, qwindowswindow.cpp calcPosition), and DXVK started Vulkan on the computer's GPU there - the
        # probable cause of f_byvalctl (windev win32) ending at its first window now and then with exit code 29
        env = dict(kw.get('env') or os.environ)
        if 'WINEDLLOVERRIDES' not in env:
            env['WINEDLLOVERRIDES'] = WINE_D3D
        kw['env'] = env
    if os.name != 'nt':
        kw['start_new_session'] = True
    p = subprocess.Popen(cmd, text=text, **kw)
    timed_out = False
    try:
        out, err = p.communicate(timeout=timeout)
    except subprocess.TimeoutExpired:
        timed_out = True
        kill_group(p)
        try:
            out, err = p.communicate(timeout=20)
        except subprocess.TimeoutExpired:     # a pipe still open in a process outside the group (a daemon)
            out, err = ('' if text else b''), ('' if text else b'')
    finally:
        if p.poll() is None:
            kill_group(p)
    r = subprocess.CompletedProcess(cmd, 124 if timed_out else p.returncode, out, err)
    r.timed_out = timed_out
    if timed_out:
        note = f"(it did not end in {timeout} seconds: stopped)"
        r.stderr = (r.stderr or ('' if text else b'')) + (note if text else note.encode())
    return r

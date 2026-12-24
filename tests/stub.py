"""Копия исходников для тестов: вызовы WFP заменены заглушками, добавлено управление из теста."""
import re, shutil


class Source:
    def __init__(self, path):
        self.path = path
        data = path.read_bytes()
        self.bom = data.startswith(b'\xef\xbb\xbf')
        self.text = data.decode('utf-8-sig').replace('\r\n', '\n')

    def save(self):
        self.path.write_bytes((b'\xef\xbb\xbf' if self.bom else b'') + self.text.replace('\n', '\r\n').encode('utf-8'))

    def replace(self, old, new):
        assert self.text.count(old) == 1, (self.path.name, self.text.count(old), old)
        self.text = self.text.replace(old, new)

    def body(self, name, code):
        m = re.search(r'(?m)^[A-Z][\w ]*[ *]*\b' + name + r' \((?:[^;{]*?)\)\n\{\n', self.text)
        assert m, (self.path.name, name)
        self.text = self.text[:m.end()] + code + self.text[self.text.index('\n}\n', m.start()):]


HOOK = r'''
#include <stdio.h>
VOID TestLog (LPCWSTR fmt, ...)
{
	WCHAR b[2048]; va_list v; FILE* fp = NULL;
	va_start (v, fmt); _vsnwprintf_s (b, 2048, _TRUNCATE, fmt, v); va_end (v);
	if (_wfopen_s (&fp, L"test.log", L"a, ccs=UTF-8") == 0) { fwprintf (fp, L"%s\n", b); fclose (fp); }
}
VOID TestHook (HWND hwnd, WPARAM op, LPARAM lp)
{
	INT id = HIWORD (op); op = LOWORD (op); if (!id) id = IDC_APPS_PROFILE;
	if (op == 1)
	{
		TestLog (L"dump %d zoom %d", id, _app_listview_getzoom ());
		for (INT i = 0; i < _r_listview_getitemcount (hwnd, id); i++)
		{
			PITEM_LISTVIEW_CONTEXT c = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, id, i);
			PR_STRING s = _r_listview_getitemtext (hwnd, id, i, 0); PITEM_APP a = _app_getappitem ((ULONG)c->id_code);
			TestLog (L"item %d|%s|g%d|chk%d|sel%d|hid%d|col%d|cnt%d|%s", i, s ? s->buffer : L"", _r_listview_getitemgroup (hwnd, id, i), _r_listview_isitemchecked (hwnd, id, i), _r_listview_isitemselected (hwnd, id, i), c->is_hidden, c->is_collapsed, c->group_count, a && a->real_path ? a->real_path->buffer : L"");
		}
		TestLog (L"end");
	}
	else if (op == 2) { SetFocus (GetDlgItem (hwnd, id)); _r_listview_setitemstate (hwnd, id, (INT)lp, LVIS_SELECTED, LVIS_SELECTED); }
	else if (op == 3) _r_listview_setitemcheck (hwnd, id, (INT)lp, !_r_listview_isitemchecked (hwnd, id, (INT)lp));
	else if (op == 4) { INT n = _r_listview_getitemcount (hwnd, id); for (INT i = 0; i < n; i++) _r_listview_setitemstate (hwnd, id, i, 0, LVIS_SELECTED); }
	else if (op == 8)
	{
		TestLog (L"cells");
		for (INT i = 0; i < _r_listview_getitemcount (hwnd, id); i++)
		{
			PITEM_LISTVIEW_CONTEXT c = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, id, i);
			PR_STRING s;
			WCHAR line[1024] = {0};
			if (c->is_hidden || c->is_collapsed) continue;
			for (INT j = 0; j < _r_listview_getcolumncount (hwnd, id); j++) { s = _r_listview_getitemtext (hwnd, id, i, j); wcscat_s (line, 1024, s ? s->buffer : L""); wcscat_s (line, 1024, L"|"); }
			TestLog (L"cell %d|%s", i, line);
		}
	}
	else if (op == 9) _app_listview_sort (hwnd, id, (LONG)lp, TRUE);
	else if (op == 10) { _r_obj_movereference ((PVOID_PTR)&config.search_string, lp ? _r_obj_createstring (L"127.0.0.1") : NULL); _app_search_applyfilter (hwnd, id, config.search_string); }
	else if (op == 5) _app_settab_id (hwnd, id);
	else if (op == 6) { PITEM_LISTVIEW_CONTEXT c = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, id, (INT)lp); PR_STRING s = _app_gettooltipbylparam (hwnd, id, c->id_code); TestLog (L"tip %s", s ? s->buffer : L"-"); }
	else if (op == 7) TestLog (L"tab %d", _app_listview_getcontext (hwnd, INT_ERROR)->listview_id);
}
'''


def prepare(project, build):
    for name in ('src', 'routine'):
        shutil.rmtree(build / name, ignore_errors=True)
        shutil.copytree(project / name, build / name)
    for path in [project / 'build.bat', *project.glob('digitalwall.*')]:
        shutil.copy(path, build)
    (build / 'bin').mkdir(exist_ok=True)
    shutil.copy(project / 'bin' / 'profile_internal.bin', build / 'bin')
    exe = build / 'bin' / '64' / 'digitalwall.exe'
    exe.unlink(missing_ok=True)  # never test an old build

    f = Source(build / 'src' / 'wfp.c')
    f.body('_wfp_getenginehandle', '\treturn NULL;')
    f.body('_wfp_isproviderinstalled', '\treturn INSTALL_ENABLED;')
    f.body('_wfp_applythread', '''\tPITEM_CONTEXT context = (PITEM_CONTEXT)arglist;
	_app_restoreinterfacestate (context->hwnd, TRUE);
	_app_setinterfacestate (context->hwnd, _r_dc_getwindowdpi (context->hwnd));
	_app_profile_save (context->hwnd);''')
    f.body('_wfp_uninitialize', '\tengine_handle;')
    f.body('_wfp_createappfilters', '''\tfor (ULONG_PTR i = 0; i < _r_obj_getlistsize (rules); i++)
	{
		PITEM_APP a = _r_obj_getlistitem (rules, i);
		TestLog (L"appfilter %d %s", a->is_enabled, a->real_path ? a->real_path->buffer : L"?");
	}
	return TRUE;''')
    f.body('_wfp_createrulefilters', '\tTestLog (L"rulefilters %d", (int)_r_obj_getlistsize (rules));\n\treturn TRUE;')
    f.body('_wfp_destroyfilters_array', '\tTestLog (L"destroy %d", (int)_r_obj_getarraysize (guids));')
    f.save()

    f = Source(build / 'src' / 'log.c')
    f.body('_wfp_logsubscribe', '\treturn;')
    f.body('_wfp_logunsubscribe', '\treturn;')
    f.save()

    f = Source(build / 'src' / 'helper.c')
    f.body('_app_wufixenable', '\treturn;')
    f.save()

    # report a connection painted before it got into its group
    f = Source(build / 'src' / 'messages.c')
    f.replace('\t\t\t\t\tif (listview_id == IDC_NETWORK)\n\t\t\t\t\t{\n\t\t\t\t\t\tptr_network = _app_network_getitem (index);\n',
              '\t\t\t\t\tif (listview_id == IDC_NETWORK)\n\t\t\t\t\t{\n'
              '\t\t\t\t\t\tTestLog (((PITEM_LISTVIEW_CONTEXT)lpnmlv->nmcd.lItemlParam)->group_count ? L"painted" : L"flash");\n'
              '\t\t\t\t\t\tptr_network = _app_network_getitem (index);\n')
    f.save()

    # any WFP call left terminates the copy
    for path in (build / 'src').glob('*.c'):
        f = Source(path)
        f.text = re.sub(r'\bFwpm\w*?\d (?=\()', 'FWPSTUB ', f.text)
        f.save()

    f = Source(build / 'src' / 'global.h')
    f.text += '''
#define FWPSTUB(...) (ExitProcess (77), (ULONG)ERROR_NOT_SUPPORTED)
VOID TestLog (LPCWSTR fmt, ...);
VOID TestHook (HWND hwnd, WPARAM op, LPARAM lp);
'''
    f.save()

    f = Source(build / 'src' / 'main.c')
    f.replace('\tswitch (msg)\n\t{\n\t\tcase WM_INITDIALOG:\n\t\t{\n\t\t\tENUM_INSTALL_TYPE',
              '\tif (msg == WM_APP + 99) { TestHook (hwnd, wparam, lparam); return TRUE; }\n'
              '\tswitch (msg)\n\t{\n\t\tcase WM_INITDIALOG:\n\t\t{\n\t\t\tENUM_INSTALL_TYPE')
    # do not depend on the real simplewall
    f.replace('if (_r_mutant_isexists (OLD_APP_NAME))', 'if (GetEnvironmentVariableW (L"DW_MUTEX", NULL, 0))')
    f.text += HOOK
    f.save()

    # allow several copies at once, also next to the real one
    f = Source(build / 'routine' / 'src' / 'rapp.c')
    f.replace('if (_r_mutant_isexists (_r_app_getmutexname ()))', 'if (FALSE)')
    f.save()

    # administrator rights are not needed without WFP
    f = Source(build / 'digitalwall.vcxproj')
    assert 'APP_NO_GUEST;' in f.text
    for old, new in (('APP_NO_GUEST;', ''),
                     ('<TreatWarningAsError>true', '<TreatWarningAsError>false'),
                     ('<SDLCheck>true', '<SDLCheck>false'),
                     ('<WholeProgramOptimization>true', '<WholeProgramOptimization>false')):
        f.text = f.text.replace(old, new)
    f.save()

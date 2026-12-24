// digitalwall, based on simplewall
// Copyright (c) 2016-2026 Henry++

// Compatibility layer between simplewall 3.9.3 and the public version of the "routine" library.
//
// simplewall 3.9.3 was written against a newer, never published "routine". The copy in ".\routine" is
// the public one, changed only for theme, toolbar and removed features. Everything that differs
// (argument order, renamed and missing functions) is translated here.
//
// Order matters: inline functions come first (they call the original library functions), macros go last.

#pragma once

#include "routine.h"
#include "rapp.h"

// "const" qualifiers differ between library versions, library does not modify these arguments
#pragma warning(disable: 4090)

#include <mscat.h>
#include <commoncontrols.h>

//
// Missing types and constants
//

typedef const R_STRINGREF *PCR_STRINGREF;

#define PCSID const SID *

#define GENERAL_ID 1337

// result is always a single file, so do not let user to select many
#define PR_FILEDIALOG_MULTISELECT 0

#define PR_SIZE_BUFFER_MINIMUM PR_SIZE_BUFFER_OVERFLOW

// unique local address (fc00::/7)
#define IN6_IS_ADDR_ULA(addr) (((addr)->s6_addr[0] & 0xFE) == 0xFC)

// wintrust.dll (win8+)
typedef BOOL (WINAPI *CCAAC2) (
	_Out_ HCATADMIN *hcat_admin,
	_In_opt_ const GUID *subsystem,
	_In_opt_ PCWSTR hash_algorithm,
	_In_opt_ PCCERT_STRONG_SIGN_PARA strong_hash_policy,
	_Reserved_ ULONG flags
	);

typedef BOOL (WINAPI *CCAHFFH2) (
	_In_ HCATADMIN hcat_admin,
	_In_ HANDLE hfile,
	_Inout_ PULONG hash_length,
	_Out_writes_bytes_to_opt_ (*hash_length, *hash_length) PBYTE hash,
	_Reserved_ ULONG flags
	);

//
// Missing functions
//

FORCEINLINE BOOLEAN compat_config_invertboolean (
	_In_ LPCWSTR key_name,
	_In_ BOOLEAN def_value,
	_In_opt_ LPCWSTR section_name
)
{
	BOOLEAN new_val;

	new_val = !_r_config_getboolean_ex (key_name, def_value, section_name);

	_r_config_setboolean_ex (key_name, new_val, section_name);

	return new_val;
}

FORCEINLINE NTSTATUS compat_fs_createhardlink (
	_In_ PR_STRINGREF path,
	_In_ PR_STRINGREF link_path
)
{
	if (CreateHardLinkW (link_path->buffer, path->buffer, NULL))
		return STATUS_SUCCESS;

	return _r_sys_doserrortontstatus (NtLastError ());
}

FORCEINLINE NTSTATUS compat_fs_setpos (
	_In_ HANDLE hfile,
	_In_ LONG64 new_pos
)
{
	LARGE_INTEGER li;

	li.QuadPart = new_pos;

	return _r_fs_setpos (hfile, &li);
}

FORCEINLINE HRESULT compat_imagelist_setsize (
	_In_ HIMAGELIST himg,
	_In_ LONG width,
	_In_ LONG height
)
{
	return ImageList_SetIconSize (himg, width, height) ? S_OK : E_FAIL;
}

FORCEINLINE BOOLEAN _r_imagelist_setimagecount (
	_In_ HIMAGELIST himg,
	_In_ ULONG count
)
{
	return !!ImageList_SetImageCount (himg, count);
}

FORCEINLINE BOOLEAN _r_imagelist_replace (
	_In_ HIMAGELIST himg,
	_In_ HBITMAP hbitmap,
	_In_opt_ HBITMAP hmask,
	_In_ INT index
)
{
	return !!ImageList_Replace (himg, index, hbitmap, hmask);
}

FORCEINLINE VOID _r_listview_scroll (
	_In_ HWND hwnd,
	_In_opt_ INT ctrl_id,
	_In_ INT scroll_pos
)
{
	HWND hctrl;
	RECT rect;
	INT count;

	hctrl = ctrl_id ? GetDlgItem (hwnd, ctrl_id) : hwnd;

	if (!hctrl)
		return;

	// listview scrolls by pixels, saved position is in the scrollbar units
	count = scroll_pos - GetScrollPos (hctrl, SB_VERT);

	if (!count)
		return;

	// report view without groups has scrollbar units in lines
	if (!ListView_IsGroupViewEnabled (hctrl) && ListView_GetView (hctrl) == LV_VIEW_DETAILS)
	{
		if (ListView_GetItemRect (hctrl, 0, &rect, LVIR_BOUNDS))
			count *= (rect.bottom - rect.top);
	}

	ListView_Scroll (hctrl, 0, count);
}

FORCEINLINE BOOLEAN _r_obj_isbyteempty (
	_In_opt_ PR_BYTE string
)
{
	return !string || !string->length || !string->buffer;
}

FORCEINLINE BOOLEAN compat_obj_enumhashtable (
	_In_ PR_HASHTABLE hashtable,
	_Out_opt_ PVOID_PTR entry_ptr,
	_Out_opt_ PULONG hash_code_ptr,
	_Inout_ PULONG_PTR enum_key
)
{
	ULONG_PTR hash_code = 0;
	BOOLEAN status;

	status = _r_obj_enumhashtable (hashtable, entry_ptr, &hash_code, enum_key);

	if (status && hash_code_ptr)
		*hash_code_ptr = (ULONG)hash_code;

	return status;
}

FORCEINLINE BOOLEAN compat_obj_enumhashtablepointer (
	_In_ PR_HASHTABLE hashtable,
	_Out_opt_ PVOID_PTR entry_ptr,
	_Out_opt_ PULONG hash_code_ptr,
	_Inout_ PULONG_PTR enum_key
)
{
	ULONG_PTR hash_code = 0;
	BOOLEAN status;

	status = _r_obj_enumhashtablepointer (hashtable, entry_ptr, &hash_code, enum_key);

	if (status && hash_code_ptr)
		*hash_code_ptr = (ULONG)hash_code;

	return status;
}

FORCEINLINE LPCWSTR _r_path_getbasename2 (
	_In_ LPCWSTR path
)
{
	LPCWSTR name = path;

	for (; *path; path++)
	{
		if (*path == L'\\' || *path == L'/')
			name = path + 1;
	}

	return name;
}

FORCEINLINE INT _r_path_getdrivenumber (
	_In_ PR_STRINGREF path
)
{
	WCHAR letter;

	if (path->length < 2 * sizeof (WCHAR) || path->buffer[1] != L':')
		return INT_ERROR;

	letter = _r_str_upper (path->buffer[0]);

	return (letter >= L'A' && letter <= L'Z') ? (letter - L'A') : INT_ERROR;
}

FORCEINLINE BOOLEAN _r_path_isnetwork (
	_In_ PR_STRINGREF path
)
{
	return !!PathIsNetworkPathW (path->buffer);
}

FORCEINLINE BOOLEAN _r_rebar_getinfo (
	_In_ HWND hwnd,
	_In_opt_ INT ctrl_id,
	_In_ UINT index,
	_Inout_ LPREBARBANDINFOW info
)
{
	return !!_r_wnd_sendmessage (hwnd, ctrl_id, RB_GETBANDINFOW, (WPARAM)index, (LPARAM)info);
}

FORCEINLINE BOOLEAN _r_rebar_setinfo (
	_In_ HWND hwnd,
	_In_opt_ INT ctrl_id,
	_In_ UINT index,
	_In_ LPREBARBANDINFOW info
)
{
	return !!_r_wnd_sendmessage (hwnd, ctrl_id, RB_SETBANDINFOW, (WPARAM)index, (LPARAM)info);
}

FORCEINLINE PLARGE_INTEGER _r_sys_gettimestamp (
	_Out_ PLARGE_INTEGER out_buffer
)
{
	NtQuerySystemTime (out_buffer);

	return out_buffer;
}

FORCEINLINE VOID _r_sys_settimer (
	_In_ HWND hwnd,
	_In_ UINT_PTR timer_id,
	_In_ UINT timeout,
	_In_opt_ TIMERPROC timer_proc
)
{
	SetTimer (hwnd, timer_id, timeout, timer_proc);
}

FORCEINLINE NTSTATUS _r_sys_terminatethread (
	_In_ HANDLE hthread,
	_In_ NTSTATUS status
)
{
	return NtTerminateThread (hthread, status);
}

FORCEINLINE NTSTATUS compat_sys_createprocess (
	_In_opt_ PR_STRINGREF file_name,
	_In_opt_ PR_STRINGREF command_line,
	_In_opt_ LPWSTR directory,
	_In_ BOOLEAN is_wait
)
{
	return _r_sys_createprocess (file_name ? file_name->buffer : NULL, command_line ? command_line->buffer : NULL, directory, is_wait);
}

typedef VOID (NTAPI *PCOMPAT_THREAD_ROUTINE) (
	_In_ PVOID arglist
	);

// the return value of thread routine is ignored by library, so it is safe to pass "VOID" routine
FORCEINLINE NTSTATUS compat_sys_createthread (
	_Out_opt_ PHANDLE thread_handle,
	_In_ HANDLE hprocess,
	_In_ PCOMPAT_THREAD_ROUTINE base_address,
	_In_opt_ PVOID arglist,
	_In_opt_ PR_ENVIRONMENT environment,
	_In_opt_ LPCWSTR thread_name
)
{
	return _r_sys_createthread (thread_handle, hprocess, (PUSER_THREAD_START_ROUTINE)(PVOID)base_address, arglist, environment, thread_name);
}

FORCEINLINE INT compat_tab_selectitem (
	_In_ HWND hwnd,
	_In_ INT ctrl_id,
	_In_ INT item_id
)
{
	_r_tab_selectitem (hwnd, ctrl_id, item_id);

	return (INT)_r_wnd_sendmessage (hwnd, ctrl_id, TCM_GETCURSEL, 0, 0);
}

FORCEINLINE BOOLEAN _r_toolbar_getidealsize (
	_In_ HWND hwnd,
	_In_opt_ INT ctrl_id,
	_In_ BOOLEAN is_height,
	_Inout_ PSIZE size
)
{
	return !!_r_wnd_sendmessage (hwnd, ctrl_id, TB_GETIDEALSIZE, (WPARAM)is_height, (LPARAM)size);
}

FORCEINLINE VOID _r_toolbar_setbuttonsize (
	_In_ HWND hwnd,
	_In_opt_ INT ctrl_id,
	_In_ LONG width,
	_In_ LONG height
)
{
	_r_wnd_sendmessage (hwnd, ctrl_id, TB_SETBUTTONSIZE, 0, MAKELPARAM (width, height));
}

FORCEINLINE VOID _r_toolbar_setpadding (
	_In_ HWND hwnd,
	_In_opt_ INT ctrl_id,
	_In_ LONG width,
	_In_ LONG height
)
{
	_r_wnd_sendmessage (hwnd, ctrl_id, TB_SETPADDING, 0, MAKELPARAM (width, height));
}

FORCEINLINE INT compat_menu_popup (
	_In_ HMENU hmenu,
	_In_ HWND hwnd,
	_In_opt_ PPOINT point,
	_In_opt_ LPARAM lparam
)
{
	INT command_id;

	command_id = _r_menu_popup (hmenu, hwnd, point, FALSE);

	// command is always sent, last argument is "lparam" for it
	if (command_id)
		_r_ctrl_sendcommand (hwnd, command_id, lparam);

	return command_id;
}

FORCEINLINE VOID _r_menu_addseparator (
	_In_ HMENU hmenu
)
{
	_r_menu_additem (hmenu, 0, NULL);
}

FORCEINLINE ULONG compat_str_gethash (
	_In_ PR_STRINGREF string,
	_In_ BOOLEAN is_ignorecase
)
{
	return _r_str_gethash2 (string, is_ignorecase);
}

FORCEINLINE ULONG compat_str_gethash2 (
	_In_ LPWSTR string,
	_In_ BOOLEAN is_ignorecase
)
{
	return _r_str_gethash (string, is_ignorecase);
}

FORCEINLINE PR_STRINGREF compat_sys_getimagepath ()
{
	static R_STRINGREF sr = {0};

	if (!sr.buffer)
		_r_obj_initializestringref (&sr, _r_sys_getimagepath ());

	return &sr;
}

FORCEINLINE NTSTATUS compat_path_makebackup (
	_In_ PR_STRINGREF path,
	_In_ BOOLEAN is_removesourcefile
)
{
	PR_STRING string;
	NTSTATUS status;

	string = _r_obj_createstring2 (path);

	status = _r_path_makebackup (string, is_removesourcefile);

	_r_obj_dereference (string);

	return status;
}

FORCEINLINE BOOLEAN compat_wnd_setcontext (
	_In_ HWND hwnd,
	_In_ ULONG property_id,
	_In_ PVOID context
)
{
	_r_wnd_setcontext (hwnd, property_id, context);

	return TRUE;
}

FORCEINLINE BOOLEAN compat_wnd_removecontext (
	_In_ HWND hwnd,
	_In_ ULONG property_id
)
{
	_r_wnd_removecontext (hwnd, property_id);

	return TRUE;
}

FORCEINLINE VOID _r_wnd_topzoder (
	_In_ HWND hwnd,
	_In_ BOOLEAN is_top
)
{
	SetWindowPos (hwnd, is_top ? HWND_TOP : HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

//
// Configuration: section name is a regular argument now
//

#define _r_config_getboolean(key, def, section) _r_config_getboolean_ex (key, def, section)
#define _r_config_getlong(key, def, section) _r_config_getlong_ex (key, def, section)
#define _r_config_getlong64(key, def, section) _r_config_getlong64_ex (key, def, section)
#define _r_config_getulong(key, def, section) _r_config_getulong_ex (key, def, section)
#define _r_config_getstringexpand(key, def, section) _r_config_getstringexpand_ex (key, def, section)

#define _r_config_setboolean(key, value, section) _r_config_setboolean_ex (key, value, section)
#define _r_config_setlong(key, value, section) _r_config_setlong_ex (key, value, section)
#define _r_config_setlong64(key, value, section) _r_config_setlong64_ex (key, value, section)
#define _r_config_setulong(key, value, section) _r_config_setulong_ex (key, value, section)
#define _r_config_setstringexpand(key, value, section) _r_config_setstringexpand_ex (key, value, section)

#define _r_config_getfont(key, logfont, dpi, section) _r_config_getfont_ex (key, logfont, dpi, section)
#define _r_config_setfont(key, logfont, dpi, section) _r_config_setfont_ex (key, logfont, dpi, section)

#define _r_config_invertboolean(key, def, section) compat_config_invertboolean (key, def, section)

//
// Output argument is the first one now
//

#define _r_calc_filetime2largeinteger(out, file_time) _r_calc_filetime2largeinteger (file_time, out)
#define _r_crypt_getfilehash(out, algorithm, path, hfile) _r_crypt_getfilehash (algorithm, path, hfile, out)
#define _r_fs_createfile(out, path, disposition, access, share, attributes, options, is_directory, allocation) _r_fs_createfile (path, disposition, access, share, attributes, options, is_directory, allocation, out)
#define _r_fs_openfile(out, path, access, share, options, is_directory) _r_fs_openfile (path, access, share, options, is_directory, out)
#define _r_imagelist_create(out, width, height, flags, initial, grow) _r_imagelist_create (width, height, flags, initial, grow, out)
#define _r_imagelist_getsystem(out, size) _r_imagelist_getsystem (size, out)
#define _r_reg_openkey(out, hroot, path, flags, access) _r_reg_openkey (hroot, path, flags, access, out)
#define _r_res_loadimage(out, hinst, type, name, format, width, height) _r_res_loadimage (hinst, type, name, format, width, height, out)
#define _r_res_queryversion(out, ver_block) _r_res_queryversion (ver_block, out)
#define _r_res_loadresource(out, hinst, type, name, lang_id) _r_res_loadresource (hinst, type, name, lang_id, out)
#define _r_str_environmentexpandstring(out, environment, name) _r_str_environmentexpandstring (environment, name, out)
#define _r_str_fromsid(out, sid) _r_str_fromsid (sid, out)
#define _r_str_fromguid(out, guid, is_uppercase) _r_str_fromguid (guid, is_uppercase, out)
#define _r_sys_compressbuffer(out, format, buffer) _r_sys_compressbuffer (format, buffer, out)
#define _r_sys_decompressbuffer(out, format, buffer) _r_sys_decompressbuffer (format, buffer, out)
#define _r_sys_getprocessimagepathbyid(out, pid, is_ntpathtodos) _r_sys_getprocessimagepathbyid (ULongToHandle (pid), is_ntpathtodos, out)
#define _r_sys_getservicesid(out, name) _r_sys_getservicesid (name, out)
#define _r_sys_getusername(out, sid, is_withdomain) _r_sys_getusername (sid, is_withdomain, out)
#define _r_sys_loadlibrary2(out, name, flags) _r_sys_loadlibrary2 (name, flags, (PVOID_PTR)(out))
#define _r_sys_loadlibraryasresource(out, name) _r_sys_loadlibraryasresource (name, (PVOID_PTR)(out))
#define _r_sys_queryprocessstring(out, hprocess, info_class) _r_sys_queryprocessstring (hprocess, info_class, out)
#define _r_sys_querytokeninformation(out, htoken, token_class) _r_sys_querytokeninformation (htoken, token_class, out)
#define _r_unixtime_to_filetime(out, unixtime) _r_unixtime_to_filetime (unixtime, out)

//
// Other changes in arguments
//

#define _r_edit_setselection(hwnd, ctrl_id, start_pos, end_pos) _r_wnd_sendmessage (hwnd, ctrl_id, EM_SETSEL, (WPARAM)(start_pos), (LPARAM)(end_pos))
#define _r_filedialog_setpath(file_dialog, path) _r_filedialog_setpath (file_dialog, (path)->buffer)
#define _r_format_interval(seconds) _r_format_interval (seconds, TRUE)
#define _r_fs_getsize(path, hfile, out) _r_fs_getsize2 (path, hfile, out)
#define _r_fs_setattributes(path, hfile, attributes) _r_fs_setattributes (hfile, path, attributes)
#define _r_fs_setpos(hfile, new_pos) compat_fs_setpos (hfile, new_pos)
#define _r_fs_createhardlink(path, link_path) compat_fs_createhardlink (path, link_path)
// "keep the image" value was changed
#define _r_toolbar_setbutton(hwnd, ctrl_id, command_id, string, style, state, image_id) _r_toolbar_setbutton (hwnd, ctrl_id, command_id, string, style, state, ((image_id) == I_DEFAULT) ? I_IMAGENONE : (image_id))
#define _r_imagelist_setsize(himg, width, height) compat_imagelist_setsize (himg, width, height)
// library passes INT_ERROR as is and the item is not inserted, it must be added to the end
#define _r_listview_additem(hwnd, ctrl_id, item_id, string, image_id, group_id, lparam) _r_listview_additem (hwnd, ctrl_id, ((item_id) == INT_ERROR) ? _r_listview_getitemcount (hwnd, ctrl_id) : (item_id), string, image_id, group_id, lparam)
#define _r_log(level, guid, title, description, code) _r_log (level, guid, title, code, description)
#define _r_menu_popup(hmenu, hwnd, point, lparam) compat_menu_popup (hmenu, hwnd, point, lparam)
#define _r_obj_addlistitem(list, item, out_index) _r_obj_addlistitem_ex (list, item, out_index)
#define _r_obj_enumhashtable(hashtable, entry, hash_code, enum_key) compat_obj_enumhashtable (hashtable, entry, hash_code, enum_key)
#define _r_obj_enumhashtablepointer(hashtable, entry, hash_code, enum_key) compat_obj_enumhashtablepointer (hashtable, entry, hash_code, enum_key)
#define _r_path_makebackup(path, is_removesourcefile) compat_path_makebackup (path, is_removesourcefile)
#define _r_path_geticon(path, out_hicon, out_icon_id) _r_path_geticon (path, out_icon_id, out_hicon)
#define _r_show_errormessage(hwnd, title, description, code, type) _r_show_errormessage (hwnd, title, code, description, type)
#define _r_str_gethash(string, is_ignorecase) compat_str_gethash (string, is_ignorecase)
#define _r_str_gethash2(string, is_ignorecase) compat_str_gethash2 (string, is_ignorecase)
#define _r_sys_createprocess(file_name, command_line, directory, is_wait) compat_sys_createprocess (file_name, command_line, directory, is_wait)
#define _r_sys_getimagepath() compat_sys_getimagepath ()
#define _r_sys_openprocess(out, pid, access) _r_sys_openprocess (ULongToHandle (pid), access, out)
#define _r_sys_querytaginformation(pid, tag) _r_sys_querytaginformation (ULongToHandle (pid), tag)
#define _r_sys_setprocessprivilege(hwnd, hprocess, privileges, count, is_enable) _r_sys_setprocessprivilege (hprocess, privileges, count, is_enable)
#define _r_sys_createthread(out, hprocess, routine, arglist, environment, name) compat_sys_createthread (out, hprocess, routine, arglist, environment, name)
#define _r_tab_selectitem(hwnd, ctrl_id, item_id) compat_tab_selectitem (hwnd, ctrl_id, item_id)
#define _r_theme_initialize(hwnd) _r_theme_initialize (hwnd, TRUE)
#define _r_wnd_adjustrectangletoworkingarea(hwnd, rectangle) _r_wnd_adjustrectangletoworkingarea (rectangle, hwnd)
#define _r_wnd_setcontext(hwnd, property_id, context) compat_wnd_setcontext (hwnd, property_id, context)
#define _r_wnd_removecontext(hwnd, property_id) compat_wnd_removecontext (hwnd, property_id)

//
// Renamed functions
//

#define _r_button_checkradio _r_ctrl_checkradio
#define _r_button_ischecked _r_ctrl_isbuttonchecked
#define _r_button_isradiochecked _r_ctrl_isradiochecked
#define _r_button_setcheck _r_ctrl_checkbutton
#define _r_button_seticon _r_ctrl_seticon
#define _r_button_setmargins _r_ctrl_setbuttonmargins
#define _r_edit_setmargin _r_ctrl_settextmargin
#define _r_edit_setreadonly _r_ctrl_setreadonly
#define _r_edit_showballoontip _r_ctrl_showballoontip
#define _r_fs_isexists _r_fs_exists
#define _r_tooltip_create _r_ctrl_createtip
#define _r_tooltip_settext _r_ctrl_settiptext
#define _r_updown_setacceleration _r_ctrl_setacceleration
#define _r_wnd_getwindowrect _r_wnd_getposition
#define _r_wnd_sendcommand _r_ctrl_sendcommand

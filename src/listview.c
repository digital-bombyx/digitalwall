// digitalwall, based on simplewall
// Copyright (c) 2016-2026 Henry++

#include "global.h"

_Ret_maybenull_
PITEM_TAB_CONTEXT _app_listview_getcontext (
	_In_ HWND hwnd,
	_In_ INT tab_id
)
{
	if (tab_id == INT_ERROR)
	{
		tab_id = _r_tab_getcurrentitem (hwnd, IDC_TAB);

		if (tab_id == INT_ERROR)
			tab_id = 0;
	}

	return (PITEM_TAB_CONTEXT)_r_tab_getitemlparam (hwnd, IDC_TAB, tab_id);
}

_Success_ (return != 0)
INT _app_listview_getbytype (
	_In_ ENUM_TYPE_DATA type
)
{
	switch (type)
	{
		case DATA_APP_REGULAR:
		case DATA_APP_DEVICE:
		case DATA_APP_NETWORK:
		case DATA_APP_PICO:
		{
			return IDC_APPS_PROFILE;
		}

		case DATA_APP_SERVICE:
		{
			return IDC_APPS_SERVICE;
		}

		case DATA_APP_UWP:
		{
			return IDC_APPS_UWP;
		}

		case DATA_RULE_BLOCKLIST:
		{
			return IDC_RULES_BLOCKLIST;
		}

		case DATA_RULE_SYSTEM:
		{
			return IDC_RULES_SYSTEM;
		}

		case DATA_RULE_SYSTEM_USER:
		case DATA_RULE_USER:
		{
			return IDC_RULES_CUSTOM;
		}

		default:
		{
			return 0;
		}
	}
}

VOID _app_listview_additems (
	_In_ HWND hwnd
)
{
	PITEM_APP ptr_app = NULL;
	PITEM_RULE ptr_rule;
	ULONG_PTR enum_key = 0;

	// add apps
	_r_queuedlock_acquireshared (&lock_apps);

	while (_r_obj_enumhashtablepointer (apps_table, (PVOID_PTR)&ptr_app, NULL, &enum_key))
	{
		_app_listview_addappitem (hwnd, ptr_app);

		// install timer
		if (ptr_app->timer > 0)
			_app_timer_set (hwnd, ptr_app, ptr_app->timer - _r_unixtime_now ());
	}

	_r_queuedlock_releaseshared (&lock_apps);

	// add rules
	_r_queuedlock_acquireshared (&lock_rules);

	for (ULONG_PTR i = 0; i < _r_obj_getlistsize (rules_list); i++)
	{
		ptr_rule = (PITEM_RULE)_r_obj_getlistitem (rules_list, i);

		if (ptr_rule)
			_app_listview_addruleitem (hwnd, ptr_rule, i, FALSE);
	}

	_r_queuedlock_releaseshared (&lock_rules);
}

VOID _app_listview_addappitem (
	_In_ HWND hwnd,
	_In_ PITEM_APP ptr_app
)
{
	INT item_id, listview_id;

	listview_id = _app_listview_getbytype (ptr_app->type);

	if (!listview_id)
		return;

	item_id = _r_listview_getitemcount (hwnd, listview_id);

	_app_listview_lock (hwnd, listview_id);

	_r_listview_additem (hwnd, listview_id, item_id, LPSTR_TEXTCALLBACK, I_IMAGECALLBACK, I_GROUPIDCALLBACK, _app_listview_createcontext (ptr_app->app_hash));
	_app_setappiteminfo (hwnd, listview_id, item_id, ptr_app);

	_app_listview_unlock (hwnd, listview_id);
}

VOID _app_listview_addruleitem (
	_In_ HWND hwnd,
	_In_ PITEM_RULE ptr_rule,
	_In_ ULONG_PTR rule_idx,
	_In_ BOOLEAN is_forapp
)
{
	INT item_id, listview_id;

	listview_id = _app_listview_getbytype (ptr_rule->type);

	if (!listview_id)
		return;

	item_id = _r_listview_getitemcount (hwnd, listview_id);

	_app_listview_lock (hwnd, listview_id);

	_r_listview_additem (hwnd, listview_id, item_id, LPSTR_TEXTCALLBACK, I_IMAGECALLBACK, I_GROUPIDCALLBACK, _app_listview_createcontext (rule_idx));
	_app_setruleiteminfo (hwnd, listview_id, item_id, ptr_rule, is_forapp);

	_app_listview_unlock (hwnd, listview_id);
}

VOID _app_listview_addnetworkitems (
	_In_ HWND hwnd,
	_In_ PR_ARRAY hashes
)
{
	PULONG hash_ptr;

	for (ULONG_PTR i = 0; i < _r_obj_getarraysize (hashes); i++)
	{
		hash_ptr = _r_obj_getarrayitem (hashes, i);

		_r_listview_additem (hwnd, IDC_NETWORK, INT_ERROR, LPSTR_TEXTCALLBACK, I_IMAGECALLBACK, I_GROUPIDCALLBACK, _app_listview_createcontext (*hash_ptr));
	}
}

VOID _app_listview_clearitems (
	_In_ HWND hwnd
)
{
	for (INT i = IDC_APPS_PROFILE; i <= IDC_RULES_CUSTOM; i++)
	{
		_r_listview_deleteallitems (hwnd, i);
	}
}

BOOLEAN _app_listview_islocked (
	_In_ HWND hwnd,
	_In_ INT ctrl_id
)
{
	return (_r_wnd_getcontext (hwnd, (USHORT_MAX - ctrl_id)) != NULL);
}

BOOLEAN _app_listview_lock (
	_In_ HWND hwnd,
	_In_ INT ctrl_id
)
{
	if (_app_listview_islocked (hwnd, ctrl_id)) // check first!
		return TRUE;

	return _r_wnd_setcontext (hwnd, (USHORT_MAX - ctrl_id), INVALID_HANDLE_VALUE);
}

BOOLEAN _app_listview_unlock (
	_In_ HWND hwnd,
	_In_ INT ctrl_id
)
{
	return _r_wnd_removecontext (hwnd, (USHORT_MAX - ctrl_id));
}

LONG_PTR _app_listview_createcontext (
	_In_ ULONG_PTR id_code
)
{
	PITEM_LISTVIEW_CONTEXT context;

	context = (PITEM_LISTVIEW_CONTEXT)_r_freelist_allocateitem (&listview_free_list);

	context->id_code = id_code;

	return (LONG_PTR)context;
}

VOID _app_listview_destroycontext (
	_In_ PITEM_LISTVIEW_CONTEXT context
)
{
	_r_freelist_deleteitem (&listview_free_list, context);
}

ULONG_PTR _app_listview_getcontextcode (
	_In_ LONG_PTR lparam
)
{
	PITEM_LISTVIEW_CONTEXT context = (PITEM_LISTVIEW_CONTEXT)lparam;

	return context->id_code;
}

_Success_ (return != 0)
ULONG _app_listview_getappcontext (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ INT item_id
)
{
	PITEM_NETWORK ptr_network;
	LPARAM lparam;
	ULONG app_hash = 0, context;

	lparam = _r_listview_getitemlparam (hwnd, listview_id, item_id);

	if (lparam == 0)
		return 0;

	context = (ULONG)_app_listview_getcontextcode (lparam);

	switch (listview_id)
	{
		case IDC_NETWORK:
		{
			ptr_network = _app_network_getitem (context);

			if (ptr_network)
			{
				app_hash = ptr_network->app_hash;

				_r_obj_dereference (ptr_network);
			}

			break;
		}

		default:
		{
			app_hash = context;
			break;
		}
	}

	return app_hash;
}

_Success_ (return != 0)
ULONG_PTR _app_listview_getitemcontext (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ INT item_id
)
{
	LONG_PTR lparam;

	lparam = _r_listview_getitemlparam (hwnd, listview_id, item_id);

	return (!lparam) ? 0 : _app_listview_getcontextcode (lparam);
}

_Success_ (return)
BOOLEAN _app_listview_isitemhidden (
	_In_ LPARAM lparam
)
{
	PITEM_LISTVIEW_CONTEXT context = (PITEM_LISTVIEW_CONTEXT)lparam;

	if (!context)
		return FALSE;

	return context->is_hidden || context->is_collapsed;
}

_Success_ (return != INT_ERROR)
INT _app_listview_finditem (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ ULONG_PTR id_code
)
{
	ULONG_PTR current_code;

	if ((listview_id >= IDC_APPS_PROFILE && listview_id <= IDC_NETWORK) || listview_id == IDC_RULE_APPS_ID || listview_id == IDC_APP_RULES_ID)
	{
		for (INT i = 0; i < _r_listview_getitemcount (hwnd, listview_id); i++)
		{
			current_code = _app_listview_getitemcontext (hwnd, listview_id, i);

			if (current_code == id_code)
				return i;
		}
	}
	else
	{
		return _r_listview_finditem (hwnd, listview_id, INT_ERROR, id_code);
	}

	return INT_ERROR;
}

VOID _app_listview_showitemby_id (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ INT item_id,
	_In_opt_ LONG scroll_pos
)
{
	INT total_count;

	_app_settab_id (hwnd, listview_id);

	total_count = _r_listview_getitemcount (hwnd, listview_id);

	if (!total_count)
		return;

	if (item_id != INT_ERROR)
	{
		item_id = _r_calc_clamp (item_id, 0, total_count - 1);

		_r_listview_setitemvisible (hwnd, listview_id, item_id);
	}

	// restore scroll position
	if (scroll_pos > 0)
		_r_listview_scroll (hwnd, listview_id, scroll_pos);
}

VOID _app_listview_showitemby_param (
	_In_ HWND hwnd,
	_In_ ULONG_PTR lparam,
	_In_ BOOLEAN is_app
)
{
	PITEM_LISTVIEW_CONTEXT context;
	PITEM_TAB_CONTEXT tab_context;
	INT item_id, listview_id = 0;

	if (is_app)
	{
		if (!_app_getappinfobyhash ((ULONG)lparam, INFO_LISTVIEW_ID, &listview_id, sizeof (INT)))
			return;
	}
	else
	{
		if (!_app_getruleinfobyid (lparam, INFO_LISTVIEW_ID, &listview_id, sizeof (INT)))
			return;
	}

	tab_context = _app_listview_getcontext (hwnd, INT_ERROR);

	if (tab_context && listview_id != tab_context->listview_id)
	{
		_app_listview_sort (hwnd, listview_id, INT_ERROR, FALSE);
		_app_listview_resize (hwnd, listview_id, FALSE);
	}

	item_id = _app_listview_finditem (hwnd, listview_id, lparam);

	// item is collapsed, so show the one which represents it
	if (is_app && item_id != INT_ERROR)
	{
		context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, item_id);

		if (context && context->is_collapsed)
			item_id = _app_listview_finditem (hwnd, listview_id, context->leader_id);
	}

	if (item_id != INT_ERROR)
	{
		_app_listview_showitemby_id (hwnd, listview_id, item_id, INT_ERROR);

		_r_wnd_toggle (hwnd, TRUE);
	}
}

VOID _app_listview_updateby_id (
	_In_ HWND hwnd,
	_In_ INT lparam,
	_In_ ULONG flags
)
{
	PITEM_TAB_CONTEXT tab_context;
	ENUM_TYPE_DATA type;
	INT listview_id;

	tab_context = _app_listview_getcontext (hwnd, INT_ERROR);

	if (!tab_context)
		return;

	if (flags & PR_UPDATE_TYPE)
	{
		type = (ENUM_TYPE_DATA)lparam;

		listview_id = (type == DATA_LISTVIEW_CURRENT) ? tab_context->listview_id : _app_listview_getbytype (type);

		if (listview_id == 0)
			return;
	}
	else
	{
		listview_id = lparam;
	}

	if ((flags & PR_UPDATE_FORCE) || (listview_id == tab_context->listview_id))
	{
		if (!(flags & PR_UPDATE_NOSETVIEW))
		{
			_app_listview_setfont (hwnd, listview_id);
			_app_listview_setview (hwnd, listview_id);
		}

		if (!(flags & PR_UPDATE_NOREFRESH))
			_app_listview_refreshgroups (hwnd, listview_id);

		if (!(flags & PR_UPDATE_NOSORT))
			_app_listview_sort (hwnd, listview_id, INT_ERROR, FALSE);

		if (!(flags & PR_UPDATE_NORESIZE))
			_app_listview_resize (hwnd, listview_id, FALSE);

		// the last one, otherwise items are visible for a moment before they are grouped
		if (!(flags & PR_UPDATE_NOREDRAW))
			_r_listview_redraw (hwnd, listview_id);
	}

	_app_refreshstatus (hwnd);
}

VOID _app_listview_updateby_param (
	_In_ HWND hwnd,
	_In_ ULONG_PTR lparam,
	_In_ ULONG flags,
	_In_ BOOLEAN is_app
)
{
	PITEM_TAB_CONTEXT tab_context;
	INT listview_id = 0;

	if (is_app)
	{
		if (!_app_getappinfobyhash ((ULONG)lparam, INFO_LISTVIEW_ID, &listview_id, sizeof (INT)))
			return;
	}
	else
	{
		if (!_app_getruleinfobyid (lparam, INFO_LISTVIEW_ID, &listview_id, sizeof (INT)))
			return;
	}

	if ((flags & PR_SETITEM_UPDATE))
		_app_listview_updateby_id (hwnd, listview_id, 0);

	if ((flags & PR_SETITEM_REDRAW))
	{
		tab_context = _app_listview_getcontext (hwnd, INT_ERROR);

		if (tab_context)
		{
			if (listview_id == tab_context->listview_id)
				_r_listview_redraw (hwnd, listview_id);
		}
	}
}

VOID _app_listview_updateitemby_param (
	_In_ HWND hwnd,
	_In_ ULONG_PTR lparam,
	_In_ BOOLEAN is_app
)
{
	PITEM_RULE ptr_rule;
	PITEM_APP ptr_app;
	INT item_id, listview_id = 0;

	if (is_app)
	{
		if (!_app_getappinfobyhash ((ULONG)lparam, INFO_LISTVIEW_ID, &listview_id, sizeof (INT)))
			return;
	}
	else
	{
		if (!_app_getruleinfobyid (lparam, INFO_LISTVIEW_ID, &listview_id, sizeof (INT)))
			return;
	}

	item_id = _app_listview_finditem (hwnd, listview_id, lparam);

	if (item_id == INT_ERROR)
		return;

	if (is_app)
	{
		ptr_app = _app_getappitem ((ULONG)lparam);

		if (!ptr_app)
			return;

		_app_listview_lock (hwnd, listview_id);
		_app_setappiteminfo (hwnd, listview_id, item_id, ptr_app);
		_app_listview_unlock (hwnd, listview_id);

		_r_obj_dereference (ptr_app);
	}
	else
	{
		ptr_rule = _app_getrulebyid (lparam);

		if (!ptr_rule)
			return;

		_app_listview_lock (hwnd, listview_id);
		_app_setruleiteminfo (hwnd, listview_id, item_id, ptr_rule, FALSE);
		_app_listview_unlock (hwnd, listview_id);

		_r_obj_dereference (ptr_rule);
	}
}

VOID _app_listview_updateitemby_id (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ INT item_id
)
{
	_r_listview_setitem (hwnd, listview_id, item_id, 0, LPSTR_TEXTCALLBACK, I_IMAGECALLBACK, I_GROUPIDCALLBACK, I_DEFAULT);
}

VOID _app_listview_loadfont (
	_In_ LONG dpi_value,
	_In_ BOOLEAN is_forced
)
{
	LOGFONT lf = {0};

	if (is_forced || !config.hfont)
	{
		SAFE_DELETE_OBJECT (config.hfont);

		_r_str_copy (lf.lfFaceName, RTL_NUMBER_OF (lf.lfFaceName), FONT_NAME);

		lf.lfWeight = FW_NORMAL;
		lf.lfHeight = _r_calc_multipledivide (_r_dc_fontsizetoheight (FONT_SIZE, dpi_value), _app_listview_getzoom (), ZOOM_DEFAULT);

		config.hfont = _app_createfont (&lf, 0, FALSE, 0);
	}
}

typedef struct _ITEM_GROUPAPP
{
	PITEM_LISTVIEW_CONTEXT context;
	PR_STRING name;
	LONG64 timestamp;
	ULONG app_hash;
	INT group_id;
	INT item_id;
} ITEM_GROUPAPP, *PITEM_GROUPAPP;

static INT _app_listview_groupapps_compare (
	_In_ PITEM_GROUPAPP item1,
	_In_ PITEM_GROUPAPP item2
)
{
	if (item1->group_id != item2->group_id)
		return (item1->group_id < item2->group_id) ? -1 : 1;

	return CompareStringOrdinal (item1->name->buffer, -1, item2->name->buffer, -1, TRUE) - CSTR_EQUAL;
}

static INT __cdecl _app_listview_groupapps_sort (
	_In_ const void* ptr1,
	_In_ const void* ptr2
)
{
	PITEM_GROUPAPP item1 = (PITEM_GROUPAPP)ptr1;
	PITEM_GROUPAPP item2 = (PITEM_GROUPAPP)ptr2;
	INT result;

	result = _app_listview_groupapps_compare (item1, item2);

	if (result)
		return result;

	// newest first, it will represent the group
	if (item1->timestamp != item2->timestamp)
		return (item1->timestamp > item2->timestamp) ? -1 : 1;

	if (item1->app_hash != item2->app_hash)
		return (item1->app_hash < item2->app_hash) ? -1 : 1;

	return 0;
}

// names of the groups expanded by user (runtime only, window thread only)
static PR_HASHTABLE expanded_groups = NULL;

// the same for connections, but by app hash
static PR_HASHTABLE expanded_connections = NULL;

static BOOLEAN _app_listview_isgroupexpanded (
	_In_ PR_STRING name
)
{
	return expanded_groups && _r_obj_findhashtable (expanded_groups, _r_str_gethash (&name->sr, TRUE));
}

VOID _app_listview_collapseall ()
{
	if (expanded_groups)
		_r_obj_clearhashtable (expanded_groups);

	if (expanded_connections)
		_r_obj_clearhashtable (expanded_connections);
}

VOID _app_listview_expandselected (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ BOOLEAN is_expand
)
{
	PITEM_LISTVIEW_CONTEXT context;
	PR_HASHTABLE *groups_ptr;
	PITEM_APP ptr_app;
	ULONG group_hash;
	INT item_id = INT_ERROR;
	BOOLEAN is_changed = FALSE;

	if (listview_id != IDC_APPS_PROFILE && listview_id != IDC_NETWORK)
		return;

	groups_ptr = (listview_id == IDC_NETWORK) ? &expanded_connections : &expanded_groups;

	if (!*groups_ptr)
		*groups_ptr = _r_obj_createhashtable (sizeof (BOOLEAN), 0x08, NULL);

	while ((item_id = _r_listview_getnextselected (hwnd, listview_id, item_id)) != INT_ERROR)
	{
		context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, item_id);

		if (!context || !(is_expand ? context->group_count > 1 : context->is_expanded))
			continue;

		if (listview_id == IDC_NETWORK)
		{
			group_hash = context->group_id;
		}
		else
		{
			ptr_app = _app_getappitem ((ULONG)context->id_code);

			if (!ptr_app)
				continue;

			group_hash = _r_obj_isstringempty (ptr_app->short_name) ? 0 : _r_str_gethash (&ptr_app->short_name->sr, TRUE);

			_r_obj_dereference (ptr_app);

			if (!group_hash)
				continue;
		}

		if (!is_expand)
		{
			_r_obj_removehashtableitem (*groups_ptr, group_hash);
		}
		else if (!_r_obj_findhashtable (*groups_ptr, group_hash))
		{
			_r_obj_addhashtableitem (*groups_ptr, group_hash, &is_expand);
		}

		is_changed = TRUE;
	}

	if (is_changed)
		_app_listview_updateby_id (hwnd, listview_id, PR_UPDATE_NOSETVIEW);
}

static VOID _app_listview_setgroup (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ INT item_id,
	_Inout_ PITEM_LISTVIEW_CONTEXT context,
	_In_ BOOLEAN is_collapsed,
	_In_ ULONG leader_id,
	_In_ ULONG group_count,
	_In_ BOOLEAN is_expanded
)
{
	BOOLEAN is_changed;

	is_changed = (!!context->is_collapsed != is_collapsed) || (!!context->is_expanded != is_expanded) || (context->group_count != group_count);

	context->is_collapsed = is_collapsed;
	context->is_expanded = is_expanded;
	context->leader_id = leader_id;
	context->group_count = group_count;

	// invisible item must not be selected
	if (is_collapsed && _r_listview_isitemselected (hwnd, listview_id, item_id))
		_r_listview_setitemstate (hwnd, listview_id, item_id, 0, LVIS_SELECTED | LVIS_FOCUSED);

	if (is_changed)
		_app_listview_updateitemby_id (hwnd, listview_id, item_id);
}

// collapse apps with the same name and the same state into one item
VOID _app_listview_groupapps (
	_In_ HWND hwnd
)
{
	PITEM_LISTVIEW_CONTEXT context;
	PITEM_GROUPAPP items;
	PITEM_APP ptr_app;
	ULONG_PTR count = 0, first, last;
	INT total_count;
	BOOLEAN is_enabled;

	// item contexts are owned by the window thread
	if (GetWindowThreadProcessId (hwnd, NULL) != GetCurrentThreadId ())
	{
		SendMessageW (hwnd, WM_GROUPAPPS, 0, 0);

		return;
	}

	total_count = _r_listview_getitemcount (hwnd, IDC_APPS_PROFILE);

	if (!total_count)
		return;

	is_enabled = _r_config_getboolean (L"IsGroupApps", TRUE, NULL);
	items = (PITEM_GROUPAPP)_r_mem_allocate (sizeof (ITEM_GROUPAPP) * total_count);

	_app_listview_lock (hwnd, IDC_APPS_PROFILE);

	for (INT i = 0; i < total_count; i++)
	{
		context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, IDC_APPS_PROFILE, i);

		if (!context)
			continue;

		ptr_app = (is_enabled && !context->is_hidden) ? _app_getappitem ((ULONG)context->id_code) : NULL;

		if (!ptr_app || _r_obj_isstringempty (ptr_app->short_name) || _app_issystemhash (ptr_app->app_hash) || ptr_app->app_hash == config.my_hash)
		{
			_app_listview_setgroup (hwnd, IDC_APPS_PROFILE, i, context, FALSE, 0, 0, FALSE);
		}
		else
		{
			items[count].context = context;
			items[count].name = (PR_STRING)_r_obj_reference (ptr_app->short_name);
			items[count].timestamp = ptr_app->timestamp;
			items[count].app_hash = ptr_app->app_hash;
			items[count].group_id = _app_getappgroupid (ptr_app);
			items[count].item_id = i;

			count += 1;
		}

		if (ptr_app)
			_r_obj_dereference (ptr_app);
	}

	if (count)
		qsort (items, count, sizeof (ITEM_GROUPAPP), &_app_listview_groupapps_sort);

	for (first = 0; first < count; first = last)
	{
		last = first + 1;

		while (last < count && _app_listview_groupapps_compare (&items[first], &items[last]) == 0)
			last += 1;

		// expanded by user, every app has its own item
		if (_app_listview_isgroupexpanded (items[first].name))
		{
			for (ULONG_PTR i = first; i < last; i++)
				_app_listview_setgroup (hwnd, IDC_APPS_PROFILE, items[i].item_id, items[i].context, FALSE, 0, 1, TRUE);

			continue;
		}

		_app_listview_setgroup (hwnd, IDC_APPS_PROFILE, items[first].item_id, items[first].context, FALSE, 0, (ULONG)(last - first), FALSE);

		for (ULONG_PTR i = first + 1; i < last; i++)
			_app_listview_setgroup (hwnd, IDC_APPS_PROFILE, items[i].item_id, items[i].context, TRUE, items[first].app_hash, 0, FALSE);
	}

	_app_listview_unlock (hwnd, IDC_APPS_PROFILE);

	for (ULONG_PTR i = 0; i < count; i++)
		_r_obj_dereference (items[i].name);

	_r_mem_free (items);
}

typedef struct _ITEM_GROUPCONNECTION
{
	PITEM_LISTVIEW_CONTEXT context;
	INT priority;
	INT item_id;
} ITEM_GROUPCONNECTION, *PITEM_GROUPCONNECTION;

static INT __cdecl _app_listview_groupconnections_sort (
	_In_ const void* ptr1,
	_In_ const void* ptr2
)
{
	PITEM_GROUPCONNECTION item1 = (PITEM_GROUPCONNECTION)ptr1;
	PITEM_GROUPCONNECTION item2 = (PITEM_GROUPCONNECTION)ptr2;

	if (item1->context->group_id != item2->context->group_id)
		return (item1->context->group_id < item2->context->group_id) ? -1 : 1;

	if (item1->priority != item2->priority)
		return (item1->priority > item2->priority) ? -1 : 1;

	if (item1->context->id_code != item2->context->id_code)
		return (item1->context->id_code < item2->context->id_code) ? -1 : 1;

	return 0;
}

// collapse connections of the same app into one item
VOID _app_listview_groupconnections (
	_In_ HWND hwnd
)
{
	PITEM_GROUPCONNECTION items;
	PITEM_LISTVIEW_CONTEXT context;
	PITEM_NETWORK ptr_network;
	ULONG_PTR count = 0, first, last;
	LONG64 download, upload, total;
	INT total_count;
	BOOLEAN is_enabled, is_expanded;

	total_count = _r_listview_getitemcount (hwnd, IDC_NETWORK);

	if (!total_count)
		return;

	// search is for connections, so show them all
	is_enabled = _r_config_getboolean (L"IsGroupApps", TRUE, NULL) && _r_obj_isstringempty (config.search_string);
	items = (PITEM_GROUPCONNECTION)_r_mem_allocate (sizeof (ITEM_GROUPCONNECTION) * total_count);

	for (INT i = 0; i < total_count; i++)
	{
		context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, IDC_NETWORK, i);

		if (!context)
			continue;

		ptr_network = _app_network_getitem ((ULONG)context->id_code);

		context->group_id = 0;
		context->group_download = INT_ERROR;
		context->group_upload = INT_ERROR;
		context->group_total = INT_ERROR;

		if (ptr_network)
		{
			context->group_id = ptr_network->app_hash;

			if (ptr_network->is_stats_initialized && !_InterlockedCompareExchange (&ptr_network->traffic_error, 0, 0))
			{
				context->group_download = _InterlockedCompareExchange64 (&ptr_network->download_speed, 0, 0);
				context->group_upload = _InterlockedCompareExchange64 (&ptr_network->upload_speed, 0, 0);
				context->group_total = _InterlockedCompareExchange64 (&ptr_network->download_total, 0, 0) + _InterlockedCompareExchange64 (&ptr_network->upload_total, 0, 0);
			}

			_r_obj_dereference (ptr_network);
		}

		if (!ptr_network || !is_enabled)
		{
			_app_listview_setgroup (hwnd, IDC_NETWORK, i, context, FALSE, 0, 0, FALSE);

			continue;
		}

		items[count].context = context;
		items[count].item_id = i;

		// keep the item which represents the group, otherwise selection jumps
		if (context->group_count > 1)
		{
			items[count].priority = 2;
		}
		else
		{
			items[count].priority = _r_listview_isitemselected (hwnd, IDC_NETWORK, i) ? 1 : 0;
		}

		count += 1;
	}

	if (count)
		qsort (items, count, sizeof (ITEM_GROUPCONNECTION), &_app_listview_groupconnections_sort);

	for (first = 0; first < count; first = last)
	{
		context = items[first].context;
		download = upload = total = INT_ERROR;

		for (last = first; last < count && items[last].context->group_id == context->group_id; last++)
		{
			if (items[last].context->group_total == INT_ERROR)
				continue;

			download = max (download, 0) + items[last].context->group_download;
			upload = max (upload, 0) + items[last].context->group_upload;
			total = max (total, 0) + items[last].context->group_total;
		}

		is_expanded = (last - first) > 1 && expanded_connections && _r_obj_findhashtable (expanded_connections, context->group_id);

		for (ULONG_PTR i = first; i < last; i++)
		{
			items[i].context->group_download = download;
			items[i].context->group_upload = upload;
			items[i].context->group_total = total;

			if (is_expanded)
			{
				_app_listview_setgroup (hwnd, IDC_NETWORK, items[i].item_id, items[i].context, FALSE, 0, 1, TRUE);
			}
			else if (i == first)
			{
				_app_listview_setgroup (hwnd, IDC_NETWORK, items[i].item_id, items[i].context, FALSE, 0, (ULONG)(last - first), FALSE);
			}
			else
			{
				_app_listview_setgroup (hwnd, IDC_NETWORK, items[i].item_id, items[i].context, TRUE, (ULONG)context->id_code, 0, FALSE);
			}
		}
	}

	_r_mem_free (items);
}

// if the item represents a group, then another connection takes its place together with selection
VOID _app_listview_deleteconnection (
	_In_ HWND hwnd,
	_In_ INT item_id
)
{
	PITEM_LISTVIEW_CONTEXT context, next_context;
	UINT state;

	context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, IDC_NETWORK, item_id);

	if (context && context->group_count > 1)
	{
		for (INT i = 0; i < _r_listview_getitemcount (hwnd, IDC_NETWORK); i++)
		{
			next_context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, IDC_NETWORK, i);

			if (!next_context || !next_context->is_collapsed || next_context->group_id != context->group_id)
				continue;

			state = (UINT)SendDlgItemMessageW (hwnd, IDC_NETWORK, LVM_GETITEMSTATE, (WPARAM)item_id, LVIS_SELECTED | LVIS_FOCUSED);

			_app_listview_setgroup (hwnd, IDC_NETWORK, i, next_context, FALSE, 0, context->group_count, FALSE);

			if (state)
				_r_listview_setitemstate (hwnd, IDC_NETWORK, i, state, state);

			break;
		}
	}

	_r_listview_deleteitem (hwnd, IDC_NETWORK, item_id);
}

// invisible items must not be affected by commands, but grouped items must be affected together with the item which represents them
VOID _app_listview_normalizeselection (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ BOOLEAN is_expand
)
{
	PITEM_LISTVIEW_CONTEXT context;
	INT item_id, total_count;

	if (!(listview_id >= IDC_APPS_PROFILE && listview_id <= IDC_NETWORK))
		return;

	total_count = _r_listview_getitemcount (hwnd, listview_id);

	_app_listview_lock (hwnd, listview_id);

	for (INT i = 0; i < total_count; i++)
	{
		if (!_r_listview_isitemselected (hwnd, listview_id, i))
			continue;

		context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, i);

		if (context && (context->is_hidden || context->is_collapsed))
			_r_listview_setitemstate (hwnd, listview_id, i, 0, LVIS_SELECTED | LVIS_FOCUSED);
	}

	if (is_expand && listview_id == IDC_APPS_PROFILE)
	{
		for (INT i = 0; i < total_count; i++)
		{
			context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, i);

			if (!context || context->is_hidden || !context->is_collapsed)
				continue;

			item_id = _app_listview_finditem (hwnd, listview_id, context->leader_id);

			if (item_id != INT_ERROR && _r_listview_isitemselected (hwnd, listview_id, item_id))
				_r_listview_setitemstate (hwnd, listview_id, i, LVIS_SELECTED, LVIS_SELECTED);
		}
	}

	_app_listview_unlock (hwnd, listview_id);
}

// paths of all apps represented by the item, empty string if there is no group
PR_STRING _app_listview_getgroupmembers (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ ULONG leader_id,
	_In_ LPCWSTR prefix
)
{
	PITEM_LISTVIEW_CONTEXT context;
	R_STRINGBUILDER sb;
	PITEM_APP ptr_app;
	INT count = 0, item_id;

	_r_obj_initializestringbuilder (&sb, 0);

	item_id = (listview_id == IDC_APPS_PROFILE) ? _app_listview_finditem (hwnd, listview_id, leader_id) : INT_ERROR;
	context = (item_id != INT_ERROR) ? (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, item_id) : NULL;

	if (!context || context->group_count < 2)
		return _r_obj_finalstringbuilder (&sb);

	for (INT i = 0; i < _r_listview_getitemcount (hwnd, listview_id); i++)
	{
		context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, i);

		if (!context || !(i == item_id || (context->is_collapsed && context->leader_id == leader_id)))
			continue;

		count += 1;

		if (count > GROUP_MEMBERS_MAX)
			continue;

		ptr_app = _app_getappitem ((ULONG)context->id_code);

		if (!ptr_app)
			continue;

		if (ptr_app->real_path)
		{
			_r_obj_appendstringbuilder (&sb, prefix);
			_r_obj_appendstringbuilder2 (&sb, &ptr_app->real_path->sr);
			_r_obj_appendstringbuilder (&sb, SZ_CRLF);
		}

		_r_obj_dereference (ptr_app);
	}

	if (count > GROUP_MEMBERS_MAX)
	{
		_r_obj_appendstringbuilder (&sb, prefix);
		_r_obj_appendstringbuilderformat (&sb, _r_locale_getstring (IDS_GROUP_MORE), count - GROUP_MEMBERS_MAX);
		_r_obj_appendstringbuilder (&sb, SZ_CRLF);
	}

	return _r_obj_finalstringbuilder (&sb);
}

LONG _app_listview_getzoom ()
{
	return _r_calc_clamp (_r_config_getlong (L"ZoomLevel", ZOOM_DEFAULT, NULL), ZOOM_MIN, ZOOM_MAX);
}

VOID _app_listview_setzoom (
	_In_ HWND hwnd,
	_In_ LONG new_zoom
)
{
	new_zoom = _r_calc_clamp (new_zoom, ZOOM_MIN, ZOOM_MAX);

	if (new_zoom == _app_listview_getzoom ())
		return;

	_r_config_setlong (L"ZoomLevel", new_zoom, NULL);

	_app_listview_loadfont (_r_dc_getwindowdpi (hwnd), TRUE);

	// other tabs are updated when they get selected
	_app_listview_updateby_id (hwnd, DATA_LISTVIEW_CURRENT, PR_UPDATE_TYPE | PR_UPDATE_FORCE | PR_UPDATE_NOREFRESH | PR_UPDATE_NOSORT);
}

LRESULT CALLBACK _app_listview_zoomproc (
	_In_ HWND hwnd,
	_In_ UINT msg,
	_In_ WPARAM wparam,
	_In_ LPARAM lparam,
	_In_ UINT_PTR subclass_id,
	_In_ ULONG_PTR ref_data
)
{
	static LONG wheel_delta = 0;

	LONG steps;

	switch (msg)
	{
		case WM_NCDESTROY:
		{
			RemoveWindowSubclass (hwnd, &_app_listview_zoomproc, subclass_id);
			break;
		}

		case WM_MOUSEWHEEL:
		{
			if (!(GET_KEYSTATE_WPARAM (wparam) & MK_CONTROL))
				break;

			wheel_delta += GET_WHEEL_DELTA_WPARAM (wparam);
			steps = wheel_delta / WHEEL_DELTA;

			if (steps)
			{
				wheel_delta -= steps * WHEEL_DELTA;

				_app_listview_setzoom ((HWND)ref_data, _app_listview_getzoom () + steps * ZOOM_STEP);
			}

			return 0;
		}
	}

	return DefSubclassProc (hwnd, msg, wparam, lparam);
}

VOID _app_listview_refreshgroups (
	_In_ HWND hwnd,
	_In_ INT listview_id
)
{
	WCHAR buffer1[0x80], buffer2[0x80];
	ULONG group1_title = 0, group2_title = 0, group3_title = 0, group4_title = 0, group5_title = 0;
	INT group1_count = 0, group2_count = 0, group3_count = 0, group4_count = 0, group5_count = 0, total_count, group_id, item_count;
	PITEM_LISTVIEW_CONTEXT context;
	BOOLEAN is_rules;

	if (!_r_listview_isgroupviewenabled (hwnd, listview_id))
		return;

	is_rules = (listview_id >= IDC_RULES_BLOCKLIST && listview_id <= IDC_RULES_CUSTOM);

	if (listview_id >= IDC_APPS_PROFILE && listview_id <= IDC_APPS_UWP)
	{
		group1_title = IDS_GROUP_ALLOWED;
		group2_title = IDS_GROUP_TIMER;
		group3_title = IDS_GROUP_SPECIAL_APPS;
		group4_title = IDS_GROUP_BLOCKED;
		group5_title = IDS_GROUP_BLOCKED;
	}
	else if (is_rules)
	{
		group1_title = IDS_GROUP_ENABLED;
		group2_title = IDS_GROUP_ENABLED;
		group3_title = IDS_GROUP_DISABLED;
	}
	else if (listview_id == IDC_RULE_APPS_ID || listview_id == IDC_NETWORK)
	{
		group1_title = IDS_TAB_APPS;
		group2_title = IDS_TAB_SERVICES;
		group3_title = IDS_TAB_PACKAGES;
	}
	else if (listview_id == IDC_APP_RULES_ID)
	{
		group1_title = IDS_TRAY_SYSTEM_RULES;
		group2_title = IDS_TRAY_USER_RULES;
	}
	else
	{
		return; // unknown listview!
	}

	if (listview_id == IDC_APPS_PROFILE)
		_app_listview_groupapps (hwnd);

	if (listview_id == IDC_NETWORK)
		_app_listview_groupconnections (hwnd);

	total_count = _r_listview_getitemcount (hwnd, listview_id);

	for (INT i = 0; i < total_count; i++)
	{
		if (listview_id == IDC_RULE_APPS_ID || listview_id == IDC_APP_RULES_ID)
		{
			if (_r_listview_isitemchecked (hwnd, listview_id, i))
				group1_count = group2_count = group3_count += 1;
		}
		else
		{
			group_id = _r_listview_getitemgroup (hwnd, listview_id, i);
			item_count = 1;

			// item represents several apps
			if (listview_id == IDC_APPS_PROFILE || listview_id == IDC_NETWORK)
			{
				context = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, i);

				if (context && context->group_count > 1)
					item_count = (INT)context->group_count;
			}

			if (group_id == 4)
			{
				group5_count += item_count;
			}
			else if (group_id == 3)
			{
				group4_count += item_count;
			}
			else if (group_id == 2)
			{
				group3_count += item_count;
			}
			else if (group_id == 1)
			{
				group2_count += item_count;
			}
			else if (group_id == 0)
			{
				group1_count += item_count;
			}
		}
	}

	if (total_count)
	{
		// set group 1 and 2 titles
		if (is_rules)
		{
			_r_str_printf (buffer1, RTL_NUMBER_OF (buffer1), L"%s (%d/%d) [%s]", _r_locale_getstring (group1_title), group1_count, total_count, _r_locale_getstring (IDS_RULE_FOR_ALL));
			_r_str_printf (buffer2, RTL_NUMBER_OF (buffer2), L"%s (%d/%d) [%s]", _r_locale_getstring (group2_title), group2_count, total_count, _r_locale_getstring (IDS_RULE_FOR_ALL));
		}
		else
		{
			_r_str_printf (buffer1, RTL_NUMBER_OF (buffer1), L"%s (%d/%d)", _r_locale_getstring (group1_title), group1_count, total_count);
			_r_str_printf (buffer2, RTL_NUMBER_OF (buffer2), L"%s (%d/%d)", _r_locale_getstring (group2_title), group2_count, total_count);
		}

		_r_listview_setgroup (hwnd, listview_id, 0, buffer1, 0, 0);
		_r_listview_setgroup (hwnd, listview_id, 1, buffer2, 0, 0);

		// set group 3 title
		if (group3_title)
		{
			_r_str_printf (buffer1, RTL_NUMBER_OF (buffer1), L"%s (%d/%d)", _r_locale_getstring (group3_title), group3_count, total_count);

			_r_listview_setgroup (hwnd, listview_id, 2, buffer1, 0, 0);
		}

		// set group 4 title
		if (group4_title)
		{
			_r_str_printf (buffer1, RTL_NUMBER_OF (buffer1), L"%s (%d/%d)", _r_locale_getstring (group4_title), group4_count, total_count);

			_r_listview_setgroup (hwnd, listview_id, 3, buffer1, 0, 0);
		}

		// set group 5 title
		if (group5_title)
		{
			_r_str_printf (buffer1, RTL_NUMBER_OF (buffer1), L"%s (%d/%d) [%s]", _r_locale_getstring (group5_title), group5_count, total_count, _r_locale_getstring (IDS_NONOTIFY));

			_r_listview_setgroup (hwnd, listview_id, 4, buffer1, 0, 0);
		}
	}
}

VOID _app_listview_resize (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ BOOLEAN is_forced
)
{
	HDC hdc_listview = NULL, hdc_header = NULL;
	HWND header = NULL, hlistview;
	PR_STRING string;
	LONG column_general_id = 0; // set general column id
	LONG calculated_width = 0, column_count, column_width, dpi_value, item_count, spacing, text_width, total_width, max_width;
	BOOLEAN is_tableview;

	if (!is_forced && !_r_config_getboolean (L"AutoSizeColumns", TRUE, NULL))
		return;

	hlistview = GetDlgItem (hwnd, listview_id);

	if (!hlistview)
		return;

	column_count = _r_listview_getcolumncount (hwnd, listview_id);

	if (!column_count)
		return;

	// get device context
	hdc_listview = GetDC (hlistview);

	if (!hdc_listview)
		goto CleanupExit;

	header = _r_listview_getheader (hwnd, listview_id);

	if (!header)
		goto CleanupExit;

	hdc_header = GetDC (header);

	if (!hdc_header)
		goto CleanupExit;

	_r_dc_fixfont (hdc_listview, hwnd, listview_id); // fix font!
	_r_dc_fixfont (hdc_header, header, 0); // fix font!

	is_tableview = (_r_listview_getview (hwnd, listview_id) == LV_VIEW_DETAILS);

	dpi_value = _r_dc_getwindowdpi (hwnd);

	max_width = _r_calc_multipledivide (_r_dc_getdpi (158, dpi_value), max (_app_listview_getzoom (), ZOOM_DEFAULT), ZOOM_DEFAULT);
	spacing = _r_dc_getsystemmetrics (SM_CXSMICON, dpi_value);

	total_width = _r_ctrl_getwidth (hwnd, listview_id);
	item_count = _r_listview_getitemcount (hwnd, listview_id);

	for (LONG i = 0; i < column_count; i++)
	{
		if (i == column_general_id)
			continue;

		// get column text width
		string = _r_listview_getcolumntext (hwnd, listview_id, i);

		if (!string)
			continue;

		column_width = _r_dc_getfontwidth (hdc_header, &string->sr, NULL) + spacing;

		_r_obj_dereference (string);

		if (column_width >= max_width)
		{
			column_width = max_width;
		}
		else
		{
			// calculate max width of listview subitems (only for details view)
			if (is_tableview)
			{
				for (INT j = 0; j < item_count; j++)
				{
					string = _r_listview_getitemtext (hwnd, listview_id, j, i);

					if (!string)
						continue;

					text_width = _r_dc_getfontwidth (hdc_listview, &string->sr, NULL) + spacing;

					_r_obj_dereference (string);

					// do not continue reaching higher and higher values for performance reason!
					if (text_width >= max_width)
					{
						column_width = max_width;
						break;
					}

					if (text_width > column_width)
						column_width = text_width;
				}
			}
		}

		_r_listview_setcolumn (hwnd, listview_id, i, NULL, column_width);

		calculated_width += column_width;
	}

	// set general column width
	_r_listview_setcolumn (hwnd, listview_id, column_general_id, NULL, max (total_width - calculated_width, max_width));

CleanupExit:

	if (hdc_listview)
		ReleaseDC (hlistview, hdc_listview);

	if (hdc_header)
		ReleaseDC (header, hdc_header);
}

VOID _app_listview_setfont (
	_In_ HWND hwnd,
	_In_ INT listview_id
)
{
	static LONG default_top = INT_ERROR;

	LVGROUPMETRICS metrics = {0};
	LONG text_height;

	if (!config.hfont)
		return;

	_r_ctrl_setfont (hwnd, listview_id, config.hfont);

	if (!(listview_id >= IDC_APPS_PROFILE && listview_id <= IDC_NETWORK))
		return;

	// height of the group header does not follow the font, so enlarge its border
	metrics.cbSize = sizeof (LVGROUPMETRICS);
	metrics.mask = LVGMF_BORDERSIZE;

	_r_wnd_sendmessage (hwnd, listview_id, LVM_GETGROUPMETRICS, 0, (LPARAM)&metrics);

	if (default_top == INT_ERROR)
		default_top = (LONG)metrics.Top;

	text_height = _r_calc_multipledivide (_r_dc_getdpi (16, _r_dc_getwindowdpi (hwnd)), max (_app_listview_getzoom () - ZOOM_DEFAULT, 0), ZOOM_DEFAULT);

	metrics.mask = LVGMF_BORDERSIZE;
	metrics.Top = (UINT)(default_top + text_height);

	_r_wnd_sendmessage (hwnd, listview_id, LVM_SETGROUPMETRICS, 0, (LPARAM)&metrics);
}

VOID _app_listview_setview (
	_In_ HWND hwnd,
	_In_ INT listview_id
)
{
	HIMAGELIST himg = NULL;
	LONG icons_size;
	BOOLEAN is_mainview;

	is_mainview = (listview_id >= IDC_APPS_PROFILE && listview_id <= IDC_NETWORK);
	icons_size = (is_mainview && _app_listview_getzoom () >= ZOOM_LARGEICONS) ? SHIL_LARGE : SHIL_SMALL;

	if ((listview_id >= IDC_RULES_BLOCKLIST && listview_id <= IDC_RULES_CUSTOM) || listview_id == IDC_APP_RULES_ID)
	{
		himg = (icons_size == SHIL_SMALL) ? config.himg_rules_small : config.himg_rules_large;
	}
	else
	{
		_r_imagelist_getsystem (&himg, icons_size);
	}

	if (himg)
		_r_listview_setimagelist (hwnd, listview_id, himg);

	_r_listview_setview (hwnd, listview_id, LV_VIEW_DETAILS);
}

// connections of one app are always together, their order inside of the group is not decided here
static INT _app_listview_compare_groups (
	_In_ HWND hwnd,
	_In_ PITEM_LISTVIEW_CONTEXT context1,
	_In_ PITEM_LISTVIEW_CONTEXT context2,
	_In_ INT item_id1,
	_In_ INT item_id2,
	_In_ LONG column_id
)
{
	PR_STRING string1 = NULL, string2 = NULL;
	LONG64 value1, value2;
	INT result = 0;

	if (column_id >= 9 && column_id <= 11)
	{
		value1 = (column_id == 9) ? context1->group_download : ((column_id == 10) ? context1->group_upload : context1->group_total);
		value2 = (column_id == 9) ? context2->group_download : ((column_id == 10) ? context2->group_upload : context2->group_total);

		if (value1 != value2)
			return (value1 < value2) ? -1 : 1;
	}
	else if (column_id != 0)
	{
		// address, port and so on are different inside of the group
		if (context1->group_count == 1 && !context1->is_expanded)
			string1 = _r_listview_getitemtext (hwnd, IDC_NETWORK, item_id1, column_id);

		if (context2->group_count == 1 && !context2->is_expanded)
			string2 = _r_listview_getitemtext (hwnd, IDC_NETWORK, item_id2, column_id);

		result = _r_str_compare_logical (string1 ? string1->buffer : L"", string2 ? string2->buffer : L"");

		if (string1)
			_r_obj_clearreference ((PVOID_PTR)&string1);

		if (string2)
			_r_obj_clearreference ((PVOID_PTR)&string2);

		if (result)
			return result;
	}

	string1 = _app_network_getappname (context1->id_code);
	string2 = _app_network_getappname (context2->id_code);

	result = _r_str_compare_logical (string1 ? string1->buffer : L"", string2 ? string2->buffer : L"");

	if (string1)
		_r_obj_dereference (string1);

	if (string2)
		_r_obj_dereference (string2);

	if (result)
		return result;

	return (context1->group_id < context2->group_id) ? -1 : 1;
}

INT CALLBACK _app_listview_compare_callback (
	_In_ LPARAM lparam1,
	_In_ LPARAM lparam2,
	_In_ LPARAM lparam
)
{
	PR_STRING item_text_1, item_text_2;
	PITEM_NETWORK ptr_network1, ptr_network2;
	WCHAR section_name[0x80];
	HWND hwnd;
	LONG64 timestamp1 = 0, timestamp2 = 0;
	LONG64 value1 = 0, value2 = 0;
	ULONG context1, context2;
	LONG column_id;
	INT item_id1, item_id2, listview_id, result = 0;
	BOOLEAN is_checked1, is_checked2, is_descend;

	hwnd = GetParent ((HWND)lparam);

	if (!hwnd)
		return 0;

	listview_id = GetDlgCtrlID ((HWND)lparam);

	if (!listview_id)
		return 0;

	item_id1 = (INT)(INT_PTR)lparam1;
	item_id2 = (INT)(INT_PTR)lparam2;

	_r_str_printf (section_name, RTL_NUMBER_OF (section_name), L"listview\\%04" TEXT (PRIX32), listview_id);

	is_descend = _r_config_getboolean (L"SortIsDescending", FALSE, section_name);
	column_id = _r_config_getlong (L"SortColumn", 0, section_name);

	if (listview_id == IDC_NETWORK)
	{
		PITEM_LISTVIEW_CONTEXT group1, group2;

		group1 = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, item_id1);
		group2 = (PITEM_LISTVIEW_CONTEXT)_r_listview_getitemlparam (hwnd, listview_id, item_id2);

		// zero is for disabled grouping
		if (group1 && group2 && group1->group_id != group2->group_id && (group1->group_count || group1->is_collapsed) && (group2->group_count || group2->is_collapsed))
		{
			result = _app_listview_compare_groups (hwnd, group1, group2, item_id1, item_id2, column_id);

			return is_descend ? -result : result;
		}
	}

	if ((_r_listview_getstyle_ex (hwnd, listview_id) & LVS_EX_CHECKBOXES) != 0)
	{
		is_checked1 = _r_listview_isitemchecked (hwnd, listview_id, item_id1);
		is_checked2 = _r_listview_isitemchecked (hwnd, listview_id, item_id2);

		if (is_checked1 != is_checked2)
		{
			if (is_checked1 && !is_checked2)
			{
				result = is_descend ? 1 : -1;
			}
			else if (!is_checked1 && is_checked2)
			{
				result = is_descend ? -1 : 1;
			}
		}
	}

	context1 = (ULONG)_app_listview_getitemcontext (hwnd, listview_id, item_id1);
	context2 = (ULONG)_app_listview_getitemcontext (hwnd, listview_id, item_id2);

	if (!result)
	{
		// timestamp sorting
		if ((listview_id >= IDC_APPS_PROFILE && listview_id <= IDC_APPS_UWP) && column_id == 1)
		{
			if (_app_getappinfobyhash (context1, INFO_TIMESTAMP, &timestamp1, sizeof (LONG64)) &&
				_app_getappinfobyhash (context2, INFO_TIMESTAMP, &timestamp2, sizeof (LONG64)))
			{
				if (timestamp1 < timestamp2)
				{
					result = -1;
				}
				else if (timestamp1 > timestamp2)
				{
					result = 1;
				}
			}
		}
		else if (listview_id == IDC_NETWORK && column_id >= 9 && column_id <= 11)
		{
			ptr_network1 = _app_network_getitem (context1);
			ptr_network2 = _app_network_getitem (context2);

			if (ptr_network1 && ptr_network2)
			{
				if (column_id == 9)
				{
					value1 = _InterlockedCompareExchange64 (&ptr_network1->download_speed, 0, 0);
					value2 = _InterlockedCompareExchange64 (&ptr_network2->download_speed, 0, 0);
				}
				else if (column_id == 10)
				{
					value1 = _InterlockedCompareExchange64 (&ptr_network1->upload_speed, 0, 0);
					value2 = _InterlockedCompareExchange64 (&ptr_network2->upload_speed, 0, 0);
				}
				else
				{
					value1 = _InterlockedCompareExchange64 (&ptr_network1->download_total, 0, 0) + _InterlockedCompareExchange64 (&ptr_network1->upload_total, 0, 0);
					value2 = _InterlockedCompareExchange64 (&ptr_network2->download_total, 0, 0) + _InterlockedCompareExchange64 (&ptr_network2->upload_total, 0, 0);
				}

				if (value1 < value2)
					result = -1;
				else if (value1 > value2)
					result = 1;
			}

			if (ptr_network1)
				_r_obj_dereference (ptr_network1);

			if (ptr_network2)
				_r_obj_dereference (ptr_network2);
		}
	}

	if (!result)
	{
		item_text_1 = _r_listview_getitemtext (hwnd, listview_id, item_id1, column_id);
		item_text_2 = _r_listview_getitemtext (hwnd, listview_id, item_id2, column_id);

		if (item_text_1 && item_text_2)
			result = _r_str_compare_logical (item_text_1->buffer, item_text_2->buffer);

		if (item_text_1)
			_r_obj_dereference (item_text_1);

		if (item_text_2)
			_r_obj_dereference (item_text_2);
	}

	return is_descend ? -result : result;
}

VOID _app_listview_sort (
	_In_ HWND hwnd,
	_In_ INT listview_id,
	_In_ LONG column_id,
	_In_ BOOLEAN is_notifycode
)
{
	WCHAR config_name[0x80];
	HWND hlistview;
	INT column_count;
	BOOLEAN is_descend;

	hlistview = GetDlgItem (hwnd, listview_id);

	// there is no sort header, so don't sort!
	if ((!hlistview || _r_wnd_getstyle (hlistview, GWL_STYLE) & (LVS_NOSORTHEADER | LVS_OWNERDATA)) != 0)
		return;

	column_count = _r_listview_getcolumncount (hwnd, listview_id);

	// there is no columns, so don't sort!
	if (!column_count)
		return;

	_r_str_printf (config_name, RTL_NUMBER_OF (config_name), L"listview\\%04" TEXT (PRIX32), listview_id);

	is_descend = _r_config_getboolean (L"SortIsDescending", FALSE, config_name);

	if (is_notifycode)
		is_descend = !is_descend;

	if (column_id == INT_ERROR)
		column_id = _r_config_getlong (L"SortColumn", 0, config_name);

	column_id = _r_calc_clamp (column_id, 0, column_count - 1); // set range

	if (is_notifycode)
	{
		_r_config_setboolean (L"SortIsDescending", is_descend, config_name);
		_r_config_setlong (L"SortColumn", column_id, config_name);
	}

	for (INT i = 0; i < column_count; i++)
	{
		_r_listview_setcolumnsortindex (hwnd, listview_id, i, 0);
	}

	_r_listview_setcolumnsortindex (hwnd, listview_id, column_id, is_descend ? -1 : 1);

	_r_listview_sort (hwnd, listview_id, &_app_listview_compare_callback, (WPARAM)hlistview);
}

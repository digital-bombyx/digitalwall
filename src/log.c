// digitalwall, based on simplewall
// Copyright (c) 2016-2026 Henry++

#include "global.h"

_Ret_maybenull_
PR_STRING _app_getlogviewer ()
{
	R_STRINGREF sr;
	PR_STRING path;

	path = _r_config_getstringexpand (L"LogViewer", LOG_VIEWER_DEFAULT, NULL);

	if (!path || !_r_fs_isexists (&path->sr))
	{
		if (path)
			_r_obj_dereference (path);

		_r_obj_initializestringref (&sr, LOG_VIEWER_DEFAULT);

		_r_str_environmentexpandstring (&path, NULL, &sr);
	}

	return path;
}

VOID _wfp_logsubscribe (
	_In_opt_ HWND hwnd,
	_In_ HANDLE engine_handle
)
{
	static R_INITONCE init_once = PR_INITONCE_INIT;
	static FWPMNES4 _FwpmNetEventSubscribe4 = NULL;
	static FWPMNES3 _FwpmNetEventSubscribe3 = NULL;
	static FWPMNES2 _FwpmNetEventSubscribe2 = NULL;
	static FWPMNES1 _FwpmNetEventSubscribe1 = NULL;

	FWPM_NET_EVENT_ENUM_TEMPLATE0 enum_template = {0};
	FWPM_NET_EVENT_SUBSCRIPTION0 subscription = {0};
	HANDLE current_handle, new_handle = NULL;
	HINSTANCE hfwpuclnt;
	NTSTATUS status;

	current_handle = _InterlockedCompareExchangePointer ((volatile PVOID_PTR)&config.hnetevent, NULL, NULL);

	if (current_handle)
		return; // already subscribed

	if (_r_initonce_begin (&init_once))
	{
		status = _r_sys_loadlibrary2 (&hfwpuclnt, L"fwpuclnt.dll", 0);

		if (NT_SUCCESS (status))
		{
			_FwpmNetEventSubscribe4 = (FWPMNES4)_r_sys_getprocaddress (hfwpuclnt, "FwpmNetEventSubscribe4", 0);
			_FwpmNetEventSubscribe3 = (FWPMNES3)_r_sys_getprocaddress (hfwpuclnt, "FwpmNetEventSubscribe3", 0);
			_FwpmNetEventSubscribe2 = (FWPMNES2)_r_sys_getprocaddress (hfwpuclnt, "FwpmNetEventSubscribe2", 0);
			_FwpmNetEventSubscribe1 = (FWPMNES1)_r_sys_getprocaddress (hfwpuclnt, "FwpmNetEventSubscribe1", 0);

			//_r_sys_freelibrary (hfwpuclnt);
		}
		else
		{
			if (hwnd)
			{
				_r_show_errormessage (hwnd, L"Could not load \"fwpuclnt.dll\" library!", NULL, status, ET_NATIVE);
			}
			else
			{
				_r_log (LOG_LEVEL_WARNING, NULL, L"_r_sys_loadlibrary", L"fwpuclnt.dll", status);
			}
		}

		_r_initonce_end (&init_once);
	}

	subscription.sessionKey = config.session_key;
	subscription.enumTemplate = &enum_template;

	status = ERROR_SERVICE_NOT_ACTIVE;

	// win10rs5+
	if (_FwpmNetEventSubscribe4)
		status = _FwpmNetEventSubscribe4 (engine_handle, &subscription, &_wfp_logcallback4, NULL, &new_handle);

	// win10rs4+
	if ((status != ERROR_SUCCESS) && _FwpmNetEventSubscribe3)
		status = _FwpmNetEventSubscribe3 (engine_handle, &subscription, &_wfp_logcallback3, NULL, &new_handle);

	// win10th1+
	if ((status != ERROR_SUCCESS) && _FwpmNetEventSubscribe2)
		status = _FwpmNetEventSubscribe2 (engine_handle, &subscription, &_wfp_logcallback2, NULL, &new_handle);

	// win8+
	if ((status != ERROR_SUCCESS) && _FwpmNetEventSubscribe1)
		status = _FwpmNetEventSubscribe1 (engine_handle, &subscription, &_wfp_logcallback1, NULL, &new_handle);

	// win7+
	if (status != ERROR_SUCCESS)
		status = FwpmNetEventSubscribe0 (engine_handle, &subscription, &_wfp_logcallback0, NULL, &new_handle);

	if (status != ERROR_SUCCESS)
	{
		if (hwnd)
		{
			_r_show_errormessage (hwnd, L"Log subscribe failed. Try again later!", NULL, status, ET_WINDOWS);
		}
		else
		{
			_r_log (LOG_LEVEL_WARNING, NULL, L"FwpmNetEventSubscribe", NULL, status);
		}
	}

	_r_toolbar_enablebutton (config.hrebar, IDC_TOOLBAR, IDM_TRAY_ENABLENOTIFICATIONS_CHK, (status == ERROR_SUCCESS));

	current_handle = _InterlockedCompareExchangePointer ((volatile PVOID_PTR)&config.hnetevent, new_handle, NULL);

	if (current_handle)
	{
		if (new_handle)
			FwpmNetEventUnsubscribe0 (engine_handle, new_handle);
	}
}

VOID _wfp_logunsubscribe (
	_In_ HANDLE engine_handle
)
{
	HANDLE current_handle;
	ULONG status;

	current_handle = _InterlockedCompareExchangePointer ((volatile PVOID_PTR)&config.hnetevent, NULL, config.hnetevent);

	if (!current_handle)
		return;

	status = FwpmNetEventUnsubscribe0 (engine_handle, current_handle);

	if (status != ERROR_SUCCESS)
		_r_log (LOG_LEVEL_WARNING, NULL, L"FwpmNetEventUnsubscribe", NULL, status);
}

VOID _wfp_logsetoption (
	_In_ HANDLE engine_handle
)
{
	FWP_VALUE0 val;
	UINT32 mask = 0;
	ULONG status;

	// configure dropped packets logging (win8+)
	if (!_r_sys_isosversiongreaterorequal (WINDOWS_8))
		return;

	// add inbound multicast and broadcast connections monitor
	if (!_r_config_getboolean (L"IsExcludeInbound", FALSE, NULL))
		mask |= FWPM_NET_EVENT_KEYWORD_INBOUND_MCAST | FWPM_NET_EVENT_KEYWORD_INBOUND_BCAST;

	// add allowed connections monitor
	if (!_r_config_getboolean (L"IsExcludeClassifyAllow", TRUE, NULL))
		mask |= FWPM_NET_EVENT_KEYWORD_CLASSIFY_ALLOW;

	// add port scanning drop connections monitor (win10 19H1+)
	if (_r_sys_isosversiongreaterorequal (WINDOWS_10_19H1) && !_r_config_getboolean (L"IsExcludePortScanningDrop", FALSE, NULL))
		mask |= FWPM_NET_EVENT_KEYWORD_PORT_SCANNING_DROP;

	// the filter engine will collect WFP network events that match any supplied key words
	RtlZeroMemory (&val, sizeof (FWP_VALUE0));

	val.type = FWP_UINT32;
	val.uint32 = mask;

	status = FwpmEngineSetOption0 (engine_handle, FWPM_ENGINE_NET_EVENT_MATCH_ANY_KEYWORDS, &val);

	if (status != ERROR_SUCCESS)
		_r_log (LOG_LEVEL_WARNING, NULL, L"FwpmEngineSetOption0", L"FWPM_ENGINE_NET_EVENT_MATCH_ANY_KEYWORDS", status);

	// enables the connection monitoring feature and starts logging creation and deletion events (and notifying any subscribers)
	RtlZeroMemory (&val, sizeof (FWP_VALUE0));

	val.type = FWP_UINT32;
	val.uint32 = !_r_config_getboolean (L"IsExcludeIPSecConnections", FALSE, NULL);

	status = FwpmEngineSetOption0 (engine_handle, FWPM_ENGINE_MONITOR_IPSEC_CONNECTIONS, &val);

	if (status != ERROR_SUCCESS)
		_r_log (LOG_LEVEL_WARNING, NULL, L"FwpmEngineSetOption0", L"FWPM_ENGINE_MONITOR_IPSEC_CONNECTIONS", status);
}

VOID CALLBACK _wfp_logcallback (
	_In_ PITEM_LOG_CALLBACK log
)
{
	PR_STRING filter_name = NULL, layer_name, path, sid_string = NULL;
	FWPM_FILTER0 *filter_ptr = NULL;
	FWPM_LAYER0 *layer_ptr = NULL;
	PITEM_LOG ptr_log;
	WCHAR buffer[0x80];
	GUID layer_guid;
	ULONG filter_weight = 0;
	BOOLEAN is_myprovider = FALSE;
	ULONG status;

	if ((log->filter_id) == 0 || (log->layer_id) == 0)
		return;

	if (log->is_allow && _r_config_getboolean (L"IsExcludeClassifyAllow", TRUE, NULL))
		return;

	status = FwpmLayerGetById0 (_wfp_getenginehandle (), log->layer_id, &layer_ptr);

	if (status != ERROR_SUCCESS || !layer_ptr)
	{
		if (status != ERROR_SUCCESS && status != FWP_E_LAYER_NOT_FOUND)
			_r_log (LOG_LEVEL_WARNING, NULL, L"FwpmLayerGetById0", NULL, status);

		return;
	}

	// do not process when tcp connection has been established, or when non-tcp traffic has been authorized
	if (IsEqualGUID (&layer_ptr->layerKey, &FWPM_LAYER_ALE_FLOW_ESTABLISHED_V4) || IsEqualGUID (&layer_ptr->layerKey, &FWPM_LAYER_ALE_FLOW_ESTABLISHED_V6))
	{
		FwpmFreeMemory0 ((PVOID_PTR)&layer_ptr);
		return;
	}

	if (IsEqualGUID (&layer_ptr->layerKey, &FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V4) || IsEqualGUID (&layer_ptr->layerKey, &FWPM_LAYER_ALE_AUTH_RECV_ACCEPT_V6))
		log->direction = FWP_DIRECTION_INBOUND; // HACK!!! (issue #581)

	RtlCopyMemory (&layer_guid, &layer_ptr->layerKey, sizeof (GUID));

	FwpmFreeMemory0 ((PVOID_PTR)&layer_ptr);

	// get filter information
	status = FwpmFilterGetById0 (_wfp_getenginehandle (), log->filter_id, &filter_ptr);

	if (status != ERROR_SUCCESS || !filter_ptr) // stupid M$ returns NULL filter_ptr when status is ERROR_SUCCESS (LOGIC over 9999)! without Billy they lose everything, stupid fucking cunts!
	{
		if (status != ERROR_SUCCESS && status != FWP_E_FILTER_NOT_FOUND)
			_r_log (LOG_LEVEL_WARNING, NULL, L"FwpmFilterGetById0", NULL, status);

		return;
	}

	layer_name = _wfp_getlayername (&layer_guid);

	if (!_r_str_isempty (filter_ptr->displayData.description))
	{
		filter_name = _r_obj_createstring (filter_ptr->displayData.description);
	}
	else if (!_r_str_isempty (filter_ptr->displayData.name))
	{
		filter_name = _r_obj_createstring (filter_ptr->displayData.name);
	}

	if (filter_ptr->weight.type == FWP_UINT8)
	{
		filter_weight = (ULONG)(filter_ptr->weight.uint8);
	}
	else if (filter_ptr->weight.type == FWP_UINT16)
	{
		filter_weight = (ULONG)(filter_ptr->weight.uint16);
	}
	else if (filter_ptr->weight.type == FWP_UINT32)
	{
		filter_weight = (ULONG)(filter_ptr->weight.uint32);
	}
	//else if (filter_ptr->weight.type == FWP_UINT64)
	//{
	//	filter_weight = (ULONG)*(filter_ptr->weight.uint64);
	//}

	if (filter_ptr->providerKey)
	{
		if (IsEqualGUID (filter_ptr->providerKey, &GUID_WfpProvider))
			is_myprovider = TRUE;
	}

	FwpmFreeMemory0 ((PVOID_PTR)&filter_ptr);

	// allocate log object
	ptr_log = (PITEM_LOG)_r_obj_allocate (sizeof (ITEM_LOG), &_app_dereferencelog);

	// copy date and time
	ptr_log->timestamp = _r_unixtime_from_filetime (&log->timestamp);

	// check token for null (not an appcontainer) (HACK!!!)
	if ((log->flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET && log->package_id)
	{
		if (RtlEqualSid (log->package_id, &SeNobodySid))
		{
			log->flags &= ~(FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET);
			log->package_id = NULL;
		}
	}

	// get package id (win8+)
	if ((log->flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET && log->package_id)
	{
		if (NT_SUCCESS (_r_str_fromsid (&sid_string, log->package_id)))
		{
			if (!_app_package_isnotexists (sid_string))
				_r_obj_clearreference ((PVOID_PTR)&sid_string);
		}
	}

	// copy converted nt device path into win32
	if ((log->flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET && sid_string)
	{
		_r_obj_swapreference ((PVOID_PTR)&ptr_log->path, sid_string);

		ptr_log->app_hash = _r_str_gethash (&ptr_log->path->sr, TRUE);
	}
	else if ((log->flags & FWPM_NET_EVENT_FLAG_APP_ID_SET) == FWPM_NET_EVENT_FLAG_APP_ID_SET && log->app_id)
	{
		path = _r_obj_createstring ((LPCWSTR)(log->app_id));

		_r_obj_movereference ((PVOID_PTR)&ptr_log->path, _r_path_dospathfromnt (&path->sr));

		ptr_log->app_hash = _r_str_gethash (&ptr_log->path->sr, TRUE);

		_r_obj_dereference (path);
	}
	else
	{
		ptr_log->app_hash = 0;
	}

	// get username information
	if ((log->flags & FWPM_NET_EVENT_FLAG_USER_ID_SET) == FWPM_NET_EVENT_FLAG_USER_ID_SET && log->user_id)
		_r_sys_getusername (&ptr_log->username, log->user_id, TRUE);

	// destination
	if ((log->flags & FWPM_NET_EVENT_FLAG_IP_VERSION_SET) == FWPM_NET_EVENT_FLAG_IP_VERSION_SET)
	{
		if (log->version == FWP_IP_VERSION_V4)
		{
			ptr_log->af = AF_INET;

			// remote address
			if ((log->flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
				ptr_log->remote_addr.S_un.S_addr = _r_byteswap_ulong (log->remote_addr4);

			// local address
			if ((log->flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
				ptr_log->local_addr.S_un.S_addr = _r_byteswap_ulong (log->local_addr4);
		}
		else if (log->version == FWP_IP_VERSION_V6)
		{
			ptr_log->af = AF_INET6;

			// remote address
			if ((log->flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET && log->remote_addr6)
				RtlCopyMemory (ptr_log->remote_addr6.u.Byte, log->remote_addr6->byteArray16, FWP_V6_ADDR_SIZE);

			// local address
			if ((log->flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET && log->local_addr6)
				RtlCopyMemory (ptr_log->local_addr6.u.Byte, log->local_addr6->byteArray16, FWP_V6_ADDR_SIZE);
		}
		else
		{
			//ptr_log->af = <unknown address family>;
		}
	}

	// ports
	if ((log->flags & FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET) == FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET)
		ptr_log->remote_port = log->remote_port;

	if ((log->flags & FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET) == FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET)
		ptr_log->local_port = log->local_port;

	// protocol
	if ((log->flags & FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET) == FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET)
	{
		ptr_log->protocol = log->protocol;

		_r_str_printf (buffer, RTL_NUMBER_OF (buffer), L"<unknown protocol> (% " TEXT (PRIu8) L")", ptr_log->protocol);

		ptr_log->protocol_str = _r_obj_createstring (_app_db_getprotoname (ptr_log->protocol, ptr_log->af, buffer));
	}

	// indicates whether the packet originated from (or was heading to) the loopback adapter
	ptr_log->is_loopback = log->is_loopback;

	// indicates FWPM_NET_EVENT_TYPE_CLASSIFY_ALLOW state
	ptr_log->is_allow = log->is_allow;

	// set filter information
	ptr_log->is_custom = (filter_weight == FWW_RULE_USER) || (filter_weight == FWW_RULE_USER_BLOCK);
	ptr_log->is_system = (filter_weight == FWW_HIGHEST) || (filter_weight == FWW_IMPORTANT);
	ptr_log->is_blocklist = (filter_weight == FWW_RULE_BLOCKLIST);

	ptr_log->direction = (FWP_DIRECTION)log->direction;
	ptr_log->filter_id = log->filter_id;

	ptr_log->is_myprovider = is_myprovider;

	ptr_log->filter_name = filter_name;
	ptr_log->layer_name = layer_name;

	_r_workqueue_queueitem (&log_queue, &_app_logthread, ptr_log);

	if (sid_string)
		_r_obj_dereference (sid_string);
}

FORCEINLINE BOOLEAN log_struct_to_f (
	_Out_ PITEM_LOG_CALLBACK log,
	_In_ ULONG version,
	_In_ LPCVOID event_data
)
{
	RtlSecureZeroMemory (log, sizeof (ITEM_LOG_CALLBACK));

	switch (version)
	{
		case WINDOWS_10_RS5:
		{
			const FWPM_NET_EVENT5 *evt = (const FWPM_NET_EVENT5*)event_data;

			if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP && evt->classifyDrop)
			{
				log->layer_id = evt->classifyDrop->layerId;
				log->filter_id = evt->classifyDrop->filterId;
				log->direction = evt->classifyDrop->msFwpDirection;
				log->is_loopback = !!evt->classifyDrop->isLoopback;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_IPSEC_KERNEL_DROP && evt->ipsecDrop)
			{
				log->layer_id = evt->ipsecDrop->layerId;
				log->filter_id = evt->ipsecDrop->filterId;
				log->direction = evt->ipsecDrop->direction;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_ALLOW && evt->classifyAllow)
			{
				log->layer_id = evt->classifyAllow->layerId;
				log->filter_id = evt->classifyAllow->filterId;
				log->direction = evt->classifyAllow->msFwpDirection;
				log->is_loopback = !!evt->classifyAllow->isLoopback;

				log->is_allow = TRUE;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP_MAC && evt->classifyDropMac)
			{
				log->layer_id = evt->classifyDropMac->layerId;
				log->filter_id = evt->classifyDropMac->filterId;
				log->direction = evt->classifyDropMac->msFwpDirection;
				log->is_loopback = !!evt->classifyDropMac->isLoopback;
			}
			else
			{
				return FALSE;
			}

			// indicates the direction of the packet transmission and set valid directions
			switch (log->direction)
			{
				case FWP_DIRECTION_IN:
				case FWP_DIRECTION_INBOUND:
				{
					log->direction = FWP_DIRECTION_INBOUND;
					break;
				}

				case FWP_DIRECTION_OUT:
				case FWP_DIRECTION_OUTBOUND:
				{
					log->direction = FWP_DIRECTION_OUTBOUND;
					break;
				}

				default:
				{
					return FALSE;
				}
			}

			log->flags = evt->header.flags;

			RtlCopyMemory (&log->timestamp, &evt->header.timeStamp, sizeof (FILETIME));

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_APP_ID_SET) == FWPM_NET_EVENT_FLAG_APP_ID_SET)
				log->app_id = evt->header.appId.data;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET)
				log->package_id = evt->header.packageSid;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_USER_ID_SET) == FWPM_NET_EVENT_FLAG_USER_ID_SET)
				log->user_id = (PSID)(evt->header.userId);

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET) == FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET)
				log->protocol = evt->header.ipProtocol;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET) == FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET)
				log->remote_port = evt->header.remotePort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET) == FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET)
				log->local_port = evt->header.localPort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_VERSION_SET) == FWPM_NET_EVENT_FLAG_IP_VERSION_SET)
			{
				log->version = evt->header.ipVersion;

				if (evt->header.ipVersion == FWP_IP_VERSION_V4)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr4 = evt->header.remoteAddrV4;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr4 = evt->header.localAddrV4;
				}
				else if (evt->header.ipVersion == FWP_IP_VERSION_V6)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr6 = &evt->header.remoteAddrV6;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr6 = &evt->header.localAddrV6;
				}
				else
				{
					log->version = FWP_IP_VERSION_NONE;
				}
			}
			else
			{
				log->version = FWP_IP_VERSION_NONE;
			}

			return TRUE;
		}

		case WINDOWS_10_RS4:
		{
			const FWPM_NET_EVENT4 *evt = (const FWPM_NET_EVENT4*)event_data;

			if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP && evt->classifyDrop)
			{
				log->layer_id = evt->classifyDrop->layerId;
				log->filter_id = evt->classifyDrop->filterId;
				log->direction = evt->classifyDrop->msFwpDirection;
				log->is_loopback = !!evt->classifyDrop->isLoopback;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_IPSEC_KERNEL_DROP && evt->ipsecDrop)
			{
				log->layer_id = evt->ipsecDrop->layerId;
				log->filter_id = evt->ipsecDrop->filterId;
				log->direction = evt->ipsecDrop->direction;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_ALLOW && evt->classifyAllow)
			{
				log->layer_id = evt->classifyAllow->layerId;
				log->filter_id = evt->classifyAllow->filterId;
				log->direction = evt->classifyAllow->msFwpDirection;
				log->is_loopback = !!evt->classifyAllow->isLoopback;

				log->is_allow = TRUE;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP_MAC && evt->classifyDropMac)
			{
				log->layer_id = evt->classifyDropMac->layerId;
				log->filter_id = evt->classifyDropMac->filterId;
				log->direction = evt->classifyDropMac->msFwpDirection;
				log->is_loopback = !!evt->classifyDropMac->isLoopback;
			}
			else
			{
				return FALSE;
			}

			// indicates the direction of the packet transmission and set valid directions
			switch (log->direction)
			{
				case FWP_DIRECTION_IN:
				case FWP_DIRECTION_INBOUND:
				{
					log->direction = FWP_DIRECTION_INBOUND;
					break;
				}

				case FWP_DIRECTION_OUT:
				case FWP_DIRECTION_OUTBOUND:
				{
					log->direction = FWP_DIRECTION_OUTBOUND;
					break;
				}

				default:
				{
					return FALSE;
				}
			}

			log->flags = evt->header.flags;

			RtlCopyMemory (&log->timestamp, &evt->header.timeStamp, sizeof (FILETIME));

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_APP_ID_SET) == FWPM_NET_EVENT_FLAG_APP_ID_SET)
				log->app_id = evt->header.appId.data;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET)
				log->package_id = evt->header.packageSid;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_USER_ID_SET) == FWPM_NET_EVENT_FLAG_USER_ID_SET)
				log->user_id = (PSID)(evt->header.userId);

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET) == FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET)
				log->protocol = evt->header.ipProtocol;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET) == FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET)
				log->remote_port = evt->header.remotePort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET) == FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET)
				log->local_port = evt->header.localPort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_VERSION_SET) == FWPM_NET_EVENT_FLAG_IP_VERSION_SET)
			{
				log->version = evt->header.ipVersion;

				if (evt->header.ipVersion == FWP_IP_VERSION_V4)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr4 = evt->header.remoteAddrV4;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr4 = evt->header.localAddrV4;
				}
				else if (evt->header.ipVersion == FWP_IP_VERSION_V6)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr6 = &evt->header.remoteAddrV6;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr6 = &evt->header.localAddrV6;
				}
				else
				{
					log->version = FWP_IP_VERSION_NONE;
				}
			}
			else
			{
				log->version = FWP_IP_VERSION_NONE;
			}

			return TRUE;
		}

		case WINDOWS_10_TH1:
		{
			const FWPM_NET_EVENT3 *evt = (const FWPM_NET_EVENT3*)event_data;

			if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP && evt->classifyDrop)
			{
				log->layer_id = evt->classifyDrop->layerId;
				log->filter_id = evt->classifyDrop->filterId;
				log->direction = evt->classifyDrop->msFwpDirection;
				log->is_loopback = !!evt->classifyDrop->isLoopback;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_IPSEC_KERNEL_DROP && evt->ipsecDrop)
			{
				log->layer_id = evt->ipsecDrop->layerId;
				log->filter_id = evt->ipsecDrop->filterId;
				log->direction = evt->ipsecDrop->direction;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_ALLOW && evt->classifyAllow)
			{
				log->layer_id = evt->classifyAllow->layerId;
				log->filter_id = evt->classifyAllow->filterId;
				log->direction = evt->classifyAllow->msFwpDirection;
				log->is_loopback = !!evt->classifyAllow->isLoopback;

				log->is_allow = TRUE;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP_MAC && evt->classifyDropMac)
			{
				log->layer_id = evt->classifyDropMac->layerId;
				log->filter_id = evt->classifyDropMac->filterId;
				log->direction = evt->classifyDropMac->msFwpDirection;
				log->is_loopback = !!evt->classifyDropMac->isLoopback;
			}
			else
			{
				return FALSE;
			}

			// indicates the direction of the packet transmission and set valid directions
			switch (log->direction)
			{
				case FWP_DIRECTION_IN:
				case FWP_DIRECTION_INBOUND:
				{
					log->direction = FWP_DIRECTION_INBOUND;
					break;
				}

				case FWP_DIRECTION_OUT:
				case FWP_DIRECTION_OUTBOUND:
				{
					log->direction = FWP_DIRECTION_OUTBOUND;
					break;
				}

				default:
				{
					return FALSE;
				}
			}

			log->flags = evt->header.flags;

			RtlCopyMemory (&log->timestamp, &evt->header.timeStamp, sizeof (FILETIME));

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_APP_ID_SET) == FWPM_NET_EVENT_FLAG_APP_ID_SET)
				log->app_id = evt->header.appId.data;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET)
				log->package_id = evt->header.packageSid;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_USER_ID_SET) == FWPM_NET_EVENT_FLAG_USER_ID_SET)
				log->user_id = (PSID)(evt->header.userId);

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET) == FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET)
				log->protocol = evt->header.ipProtocol;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET) == FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET)
				log->remote_port = evt->header.remotePort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET) == FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET)
				log->local_port = evt->header.localPort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_VERSION_SET) == FWPM_NET_EVENT_FLAG_IP_VERSION_SET)
			{
				log->version = evt->header.ipVersion;

				if (evt->header.ipVersion == FWP_IP_VERSION_V4)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr4 = evt->header.remoteAddrV4;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr4 = evt->header.localAddrV4;
				}
				else if (evt->header.ipVersion == FWP_IP_VERSION_V6)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr6 = &evt->header.remoteAddrV6;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr6 = &evt->header.localAddrV6;
				}
				else
				{
					log->version = FWP_IP_VERSION_NONE;
				}
			}
			else
			{
				log->version = FWP_IP_VERSION_NONE;
			}

			return TRUE;
		}

		case WINDOWS_8:
		{
			const FWPM_NET_EVENT2 *evt = (const FWPM_NET_EVENT2*)event_data;

			if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP && evt->classifyDrop)
			{
				log->layer_id = evt->classifyDrop->layerId;
				log->filter_id = evt->classifyDrop->filterId;
				log->direction = evt->classifyDrop->msFwpDirection;
				log->is_loopback = !!evt->classifyDrop->isLoopback;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_IPSEC_KERNEL_DROP && evt->ipsecDrop)
			{
				log->layer_id = evt->ipsecDrop->layerId;
				log->filter_id = evt->ipsecDrop->filterId;
				log->direction = evt->ipsecDrop->direction;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_ALLOW && evt->classifyAllow)
			{
				log->layer_id = evt->classifyAllow->layerId;
				log->filter_id = evt->classifyAllow->filterId;
				log->direction = evt->classifyAllow->msFwpDirection;
				log->is_loopback = !!evt->classifyAllow->isLoopback;

				log->is_allow = TRUE;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP_MAC && evt->classifyDropMac)
			{
				log->layer_id = evt->classifyDropMac->layerId;
				log->filter_id = evt->classifyDropMac->filterId;
				log->direction = evt->classifyDropMac->msFwpDirection;
				log->is_loopback = !!evt->classifyDropMac->isLoopback;
			}
			else
			{
				return FALSE;
			}

			// indicates the direction of the packet transmission and set valid directions
			switch (log->direction)
			{
				case FWP_DIRECTION_IN:
				case FWP_DIRECTION_INBOUND:
				{
					log->direction = FWP_DIRECTION_INBOUND;
					break;
				}

				case FWP_DIRECTION_OUT:
				case FWP_DIRECTION_OUTBOUND:
				{
					log->direction = FWP_DIRECTION_OUTBOUND;
					break;
				}

				default:
				{
					return FALSE;
				}
			}

			log->flags = evt->header.flags;

			RtlCopyMemory (&log->timestamp, &evt->header.timeStamp, sizeof (FILETIME));

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_APP_ID_SET) == FWPM_NET_EVENT_FLAG_APP_ID_SET)
				log->app_id = evt->header.appId.data;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET) == FWPM_NET_EVENT_FLAG_PACKAGE_ID_SET)
				log->package_id = evt->header.packageSid;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_USER_ID_SET) == FWPM_NET_EVENT_FLAG_USER_ID_SET)
				log->user_id = (PSID)(evt->header.userId);

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET) == FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET)
				log->protocol = evt->header.ipProtocol;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET) == FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET)
				log->remote_port = evt->header.remotePort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET) == FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET)
				log->local_port = evt->header.localPort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_VERSION_SET) == FWPM_NET_EVENT_FLAG_IP_VERSION_SET)
			{
				log->version = evt->header.ipVersion;

				if (evt->header.ipVersion == FWP_IP_VERSION_V4)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr4 = evt->header.remoteAddrV4;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr4 = evt->header.localAddrV4;
				}
				else if (evt->header.ipVersion == FWP_IP_VERSION_V6)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr6 = &evt->header.remoteAddrV6;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr6 = &evt->header.localAddrV6;
				}
				else
				{
					log->version = FWP_IP_VERSION_NONE;
				}
			}
			else
			{
				log->version = FWP_IP_VERSION_NONE;
			}

			return TRUE;
		}

		case WINDOWS_7:
		{
			const FWPM_NET_EVENT1 *evt = (const FWPM_NET_EVENT1*)event_data;

			if (evt->type == FWPM_NET_EVENT_TYPE_CLASSIFY_DROP && evt->classifyDrop)
			{
				log->layer_id = evt->classifyDrop->layerId;
				log->filter_id = evt->classifyDrop->filterId;
				log->direction = evt->classifyDrop->msFwpDirection;
				log->is_loopback = !!evt->classifyDrop->isLoopback;
			}
			else if (evt->type == FWPM_NET_EVENT_TYPE_IPSEC_KERNEL_DROP && evt->ipsecDrop)
			{
				log->layer_id = evt->ipsecDrop->layerId;
				log->filter_id = evt->ipsecDrop->filterId;
				log->direction = evt->ipsecDrop->direction;
			}
			else
			{
				return FALSE;
			}

			// indicates the direction of the packet transmission and set valid directions
			switch (log->direction)
			{
				case FWP_DIRECTION_IN:
				case FWP_DIRECTION_INBOUND:
				{
					log->direction = FWP_DIRECTION_INBOUND;
					break;
				}

				case FWP_DIRECTION_OUT:
				case FWP_DIRECTION_OUTBOUND:
				{
					log->direction = FWP_DIRECTION_OUTBOUND;
					break;
				}

				default:
				{
					return FALSE;
				}
			}

			log->flags = evt->header.flags;

			RtlCopyMemory (&log->timestamp, &evt->header.timeStamp, sizeof (FILETIME));

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_APP_ID_SET) == FWPM_NET_EVENT_FLAG_APP_ID_SET)
				log->app_id = evt->header.appId.data;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_USER_ID_SET) == FWPM_NET_EVENT_FLAG_USER_ID_SET)
				log->user_id = (PSID)(evt->header.userId);

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET) == FWPM_NET_EVENT_FLAG_IP_PROTOCOL_SET)
				log->protocol = evt->header.ipProtocol;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET) == FWPM_NET_EVENT_FLAG_REMOTE_PORT_SET)
				log->remote_port = evt->header.remotePort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET) == FWPM_NET_EVENT_FLAG_LOCAL_PORT_SET)
				log->local_port = evt->header.localPort;

			if ((evt->header.flags & FWPM_NET_EVENT_FLAG_IP_VERSION_SET) == FWPM_NET_EVENT_FLAG_IP_VERSION_SET)
			{
				log->version = evt->header.ipVersion;

				if (evt->header.ipVersion == FWP_IP_VERSION_V4)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr4 = evt->header.remoteAddrV4;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr4 = evt->header.localAddrV4;
				}
				else if (evt->header.ipVersion == FWP_IP_VERSION_V6)
				{
					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET) == FWPM_NET_EVENT_FLAG_REMOTE_ADDR_SET)
						log->remote_addr6 = &evt->header.remoteAddrV6;

					if ((evt->header.flags & FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET) == FWPM_NET_EVENT_FLAG_LOCAL_ADDR_SET)
						log->local_addr6 = &evt->header.localAddrV6;
				}
				else
				{
					log->version = FWP_IP_VERSION_NONE;
				}
			}
			else
			{
				log->version = FWP_IP_VERSION_NONE;
			}

			return TRUE;
		}

		default:
		{
			_r_log (LOG_LEVEL_INFO, NULL, TEXT (__FUNCTION__), NULL, STATUS_UNKNOWN_REVISION);

			return FALSE;
		}
	}
}

// win7+ callback
VOID CALLBACK _wfp_logcallback0 (
	_Inout_ PVOID context,
	_In_ const FWPM_NET_EVENT1* event_data
)
{
	ITEM_LOG_CALLBACK log;

	if (log_struct_to_f (&log, WINDOWS_7, event_data))
		_wfp_logcallback (&log);
}

// win8+ callback
VOID CALLBACK _wfp_logcallback1 (
	_Inout_ PVOID context,
	_In_ const FWPM_NET_EVENT2* event_data
)
{
	ITEM_LOG_CALLBACK log;

	if (log_struct_to_f (&log, WINDOWS_8, event_data))
		_wfp_logcallback (&log);
}

// win10th1+ callback
VOID CALLBACK _wfp_logcallback2 (
	_Inout_ PVOID context,
	_In_ const FWPM_NET_EVENT3* event_data
)
{
	ITEM_LOG_CALLBACK log;

	if (log_struct_to_f (&log, WINDOWS_10_TH1, event_data))
		_wfp_logcallback (&log);
}

// win10rs4+ callback
VOID CALLBACK _wfp_logcallback3 (
	_Inout_ PVOID context,
	_In_ const FWPM_NET_EVENT4* event_data
)
{
	ITEM_LOG_CALLBACK log;

	if (log_struct_to_f (&log, WINDOWS_10_RS4, event_data))
		_wfp_logcallback (&log);
}

// win10rs5+ callback
VOID CALLBACK _wfp_logcallback4 (
	_Inout_ PVOID context,
	_In_ const FWPM_NET_EVENT5* event_data
)
{
	ITEM_LOG_CALLBACK log;

	if (log_struct_to_f (&log, WINDOWS_10_RS5, event_data))
		_wfp_logcallback (&log);
}

VOID NTAPI _app_logthread (
	_In_ PVOID arglist
)
{
	PITEM_APP ptr_app = NULL;
	PITEM_LOG ptr_log;
	HWND hwnd;
	BOOLEAN is_exludeallow, is_exludeblocklist, is_exludestealth, is_notexist, is_notificationenabled, is_silent = FALSE;
	BOOLEAN is_autoruleapplied = FALSE;

	hwnd = _r_app_gethwnd ();

	ptr_log = (PITEM_LOG)arglist;

	// apps collector
	is_notexist = ptr_log->app_hash && !ptr_log->is_allow && !_app_isappfound (ptr_log->app_hash);

	if (is_notexist)
	{
		ptr_app = _app_addapplication (hwnd, DATA_UNKNOWN, ptr_log->path, NULL, NULL);

		if (ptr_app)
		{
			ptr_log->app_hash = ptr_app->app_hash;

			if (hwnd)
				_app_listview_updateby_id (hwnd, ptr_app->type, PR_UPDATE_TYPE);

			_app_profile_save (hwnd);
		}
	}

	if (!ptr_app)
		ptr_app = _app_getappitem (ptr_log->app_hash);

	// auto rules (publisher / path pattern) decide silently, without a notification
	if (ptr_app && ptr_log->is_myprovider && !ptr_log->is_allow)
	{
		if (_app_autorules_applytoapp (hwnd, ptr_app, TRUE))
		{
			is_autoruleapplied = TRUE;

			_app_profile_save (hwnd);
		}
	}

	is_notificationenabled = _r_config_getboolean (L"IsNotificationsEnabled", TRUE, NULL);
	is_exludeallow = !(ptr_log->is_allow && _r_config_getboolean (L"IsExcludeClassifyAllow", TRUE, NULL));
	is_exludestealth = !(ptr_log->is_system && _r_config_getboolean (L"IsExcludeStealth", TRUE, NULL));
	is_exludeblocklist = !(ptr_log->is_blocklist && _r_config_getboolean (L"IsExcludeBlocklist", TRUE, NULL)) && !(ptr_log->is_custom && _r_config_getboolean (L"IsExcludeCustomRules", TRUE, NULL));

	if (is_notificationenabled && is_exludestealth && is_exludeallow)
	{
		// get network string
		ptr_log->remote_addr_str = _app_formataddress (ptr_log->af, ptr_log->protocol, &ptr_log->remote_addr, 0, 0);
		ptr_log->local_addr_str = _app_formataddress (ptr_log->af, ptr_log->protocol, &ptr_log->local_addr, 0, 0);

		// display notification
		if (is_notificationenabled && !is_autoruleapplied && ptr_app && ptr_log->is_myprovider && !ptr_log->is_allow && is_exludeblocklist)
		{
			if (_app_getappinfo (ptr_app, INFO_IS_SILENT, &is_silent, sizeof (BOOLEAN)) && !is_silent)
				_app_notify_addobject (hwnd, ptr_log, ptr_app);
		}
	}

	if (ptr_app)
		_r_obj_dereference (ptr_app);

	_r_obj_dereference (ptr_log);
}

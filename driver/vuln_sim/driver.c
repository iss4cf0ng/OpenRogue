// driver.c
// BYOVD test

#include <ntddk.h>

#define DEVICE_NAME_STR L"\\Device\\VulnSim"
#define SYMLINK_NAME_STR L"\\DosDevices\\VulnSim"

#define IOCTL_VULNSIM_PING CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

VOID VulnSimUnload(_In_ PDRIVER_OBJECT DriverObject)
{
	UNICODE_STRING symLink;
	RtlInitUnicodeString(&symLink, SYMLINK_NAME_STR);

	IoDeleteSymbolicLink(&symLink);

	if (DriverObject && DriverObject->DeviceObject)
	{
		IoDeleteDevice(DriverObject->DeviceObject);
	}
}

NTSTATUS VulnSimCreateClose(_In_ PDEVICE_OBJECT DeviceObject, _Inout_ PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);

	Irp->IoStatus.Status = STATUS_SUCCESS;
	Irp->IoStatus.Information = 0;
	IoCompleteRequest(Irp, IO_NO_INCREMENT);

	return STATUS_SUCCESS;
}

NTSTATUS VulnSimDeviceControl(_In_ PDEVICE_OBJECT DeviceObject, _Inout_ PIRP Irp)
{
	UNREFERENCED_PARAMETER(DeviceObject);

	PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(Irp);
	NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
	ULONG_PTR info = 0;

	if (stack)
	{
		ULONG code = stack->Parameters.DeviceIoControl.IoControlCode;
		if (code == IOCTL_VULNSIM_PING)
		{
			status = STATUS_SUCCESS;
			info = 0;
		}
	}

	Irp->IoStatus.Status = status;
	Irp->IoStatus.Information = info;
	
	IoCompleteRequest(Irp, IO_NO_INCREMENT);

	return status;
}

NTSTATUS DriverEntry(_In_ PDRIVER_OBJECT DriverObject, _In_ PUNICODE_STRING RegistryPath)
{
	UNREFERENCED_PARAMETER(RegistryPath);

	UNICODE_STRING deviceName;
	UNICODE_STRING symLink;
	PDEVICE_OBJECT deviceObject = NULL;
	NTSTATUS status;

	RtlInitUnicodeString(&deviceName, DEVICE_NAME_STR);
	RtlInitUnicodeString(&symLink, SYMLINK_NAME_STR);

	status = IoCreateDevice(
		DriverObject,
		0,
		&deviceName,
		FILE_DEVICE_UNKNOWN,
		FILE_DEVICE_SECURE_OPEN,
		FALSE,
		&deviceObject
	);
	if (!NT_SUCCESS(status))
	{
		return status;
	}

	status = IoCreateSymbolicLink(&symLink, &deviceName);
	if (!NT_SUCCESS(status))
	{
		IoDeleteDevice(deviceObject);
		return status;
	}

	DriverObject->MajorFunction[IRP_MJ_CREATE] = VulnSimCreateClose;
	DriverObject->MajorFunction[IRP_MJ_CLOSE] = VulnSimCreateClose;
	DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = VulnSimDeviceControl;
	DriverObject->DriverUnload = VulnSimUnload;

	return STATUS_SUCCESS;
}
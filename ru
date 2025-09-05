#!/bin/bash

# USB vendor/product IDs
VENDOR="09fb"
PRODUCT="6810"

# Unbind USB device (reset)
echo "Resetting USB device..."
for d in /sys/bus/usb/devices/*; do
    if [ -f "$d/idVendor" ] && [ -f "$d/idProduct" ]; then
        VID=$(cat "$d/idVendor")
        PID=$(cat "$d/idProduct")
        if [[ "$VID" == "$VENDOR" && "$PID" == "$PRODUCT" ]]; then
            echo "$d"
            echo "$d" > /sys/bus/usb/drivers/usb/unbind
            sleep 1
            echo "$d" > /sys/bus/usb/drivers/usb/bind
            echo "USB device reset: $d"
        fi
    fi
done

# Wait for kernel to create ttyUSB
sleep 2
echo "Done. Check /dev/ttyUSB0"

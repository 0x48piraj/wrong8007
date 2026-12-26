#!/bin/sh
#
# Powers the machine off without waiting for services

sync &
sleep 1

systemctl poweroff --force --force

echo o > /proc/sysrq-trigger

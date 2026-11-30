#!/bin/bash

if [[ "$1" == "wifi" ]]; then
    tc qdisc replace dev lo root netem delay 35ms 15ms 25% loss 1% 25%
elif [[ "$1" == "lte" ]]; then
    tc qdisc replace dev lo root netem delay 80ms 35ms 30% loss 3% 40% duplicate 0.5%
elif [[ "$1" == "off" ]]; then
    tc qdisc del dev lo root
else
    echo "Usage: sudo $0 <wifi|lte|off>"
fi

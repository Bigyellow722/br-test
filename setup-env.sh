#! /bin/bash

function setup {
    sudo ip link add name "br0" type bridge
    sudo ip tuntap add dev tap0 mode tap
    sudo ip tuntap add dev tap1 mode tap
    sudo ip link set dev tap0 master br0
    sudo ip link set dev tap1 master br0
    sudo ip link set dev tap0 up
    sudo ip link set dev tap1 up
    sudo ip link set dev br0 up
}


function cleanup {
    sudo ip link set dev tap0 nomaster
    sudo ip link set dev tap1 nomaster
    sudo ip link delete br0
    sudo ip tuntap del dev tap0 mode tap
    sudo ip tuntap del dev tap1 mode tap
}


while getopts "sc" opt; do
    case $opt in
	s)
	    echo "setup"
	    setup
	    ;;
	c)
	    echo "cleanup"
	    cleanup
	    ;;
	\?)
	    ;;
    esac
done

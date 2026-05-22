# Energy Meter Reader

## Zephyr Getting Started

Make sure Host Tools are setup for Zephyr OS. 
[Zephyr Getting Started](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)

**Setup Python venv**
```
python -m venv ./.venv
./venv/Scripts/activate
```

**Install West**
```
pip install west
```

**West Update**
```
west update
west packages pip --install
# Fetch Binary Blobs if necessary
west blobs fetch hal_espressif
```
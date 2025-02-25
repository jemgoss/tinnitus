# Tinnitus audio experiments

Trying to simulate the sound generator in my head...

## JACK clients:
- `tone` is a sign wave generator.
- `jnoise` is a white and/or pink noise generator.
It comes from `git clone https://git.launchpad.net/ubuntu/+source/jnoise`.
(Actually, I grabbed the original from somewhere else).

## Build
```shell
make tone
cd jnoise; make; cd -
```
## Run
Start jack. Then:

```shell
./build/tone 174 0.2 &
./jnoise/jnoise pink -30 &
```

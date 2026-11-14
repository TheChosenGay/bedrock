PRESET ?= macos-arm64-debug

.PHONY: configure build run-editor run-game clean

configure:
	cmake --preset $(PRESET)
	cp build/$(PRESET)/compile_commands.json compile_commands.json

build: configure
	cmake --build --preset $(PRESET)

run-editor: build
	./build/$(PRESET)/editor/editor

run-game: build
	./build/$(PRESET)/game/game

clean:
	cmake --build --preset $(PRESET) --target clean

name: PCE test
on: [push, workflow_dispatch]
jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Build ELF reader
        run: g++ -Wall -Wextra -o pce src/app/main.cpp
      - name: Run ELF reader
        run: ./pce && cat phoenix_report.txt
      - name: Build and run CPU scan (Linux, for logic check)
        run: |
          g++ -Wall -Wextra -DPCE_LOCAL -o pce_cpu ps4/main.cpp
          ./pce_cpu
          cat pce_stage.txt
  ps4-build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install clang and lld
        run: sudo apt-get update && sudo apt-get install -y clang lld
      - name: Install libssl1.1 (needed by PkgTool)
        run: |
          echo "deb http://security.ubuntu.com/ubuntu focal-security main" | sudo tee /etc/apt/sources.list.d/focal-security.list
          sudo apt-get update
          sudo apt-get install -y libssl1.1
      - name: Download toolchain
        env:
          GH_TOKEN: ${{ github.token }}
        run: |
          mkdir -p $HOME/oo
          gh release download v0.5.4 --repo OpenOrbis/OpenOrbis-PS4-Toolchain --pattern 'toolchain-llvm-18.tar.gz' --dir $HOME/oo
          tar -xzf $HOME/oo/toolchain-llvm-18.tar.gz -C $HOME/oo
      - name: Find toolchain root
        run: |
          BINDIR=$(find $HOME/oo -type d -path '*/bin/linux' | head -1)
          OO=$(dirname $(dirname "$BINDIR"))
          echo "OO_PS4_TOOLCHAIN=$OO" >> $GITHUB_ENV
      - name: Build Phoenix PCE PKG
        env:
          DOTNET_SYSTEM_GLOBALIZATION_INVARIANT: "1"
          CLR_OPENSSL_VERSION_OVERRIDE: "1.1"
        run: |
          chmod +x $OO_PS4_TOOLCHAIN/bin/linux/* || true
          if [ ! -d "$OO_PS4_TOOLCHAIN/samples/_common" ] || [ ! -d "$OO_PS4_TOOLCHAIN/samples/hello_world" ]; then
            git clone --depth 1 https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain.git $HOME/tcsrc
            mkdir -p $OO_PS4_TOOLCHAIN/samples
            cp -r $HOME/tcsrc/samples/. $OO_PS4_TOOLCHAIN/samples/
          fi
          mkdir -p $HOME/build
          cp -r $OO_PS4_TOOLCHAIN/samples $HOME/build/samples
          cd $HOME/build/samples/hello_world
          rm -f hello_world/*.c hello_world/*.cpp hello_world/*.h
          cp $GITHUB_WORKSPACE/ps4/main.cpp $GITHUB_WORKSPACE/ps4/cpu_scan.h hello_world/
          mkdir -p src/emu
          cp $GITHUB_WORKSPACE/src/emu/*.h src/emu/
          sed -i -e 's/^TITLE[[:space:]]*:=.*/TITLE := Phoenix PCE/' -e 's/^TITLE_ID[[:space:]]*:=.*/TITLE_ID := PHNX00001/' -e 's/^CONTENT_ID[[:space:]]*:=.*/CONTENT_ID := IV0000-PHNX00001_00-PHOENIXPCE000000/' Makefile
          make
          ls -la *.pkg
      - name: Upload PKG
        uses: actions/upload-artifact@v4
        with:
          name: phoenix-pce-pkg
          path: /home/runner/build/samples/hello_world/*.pkg

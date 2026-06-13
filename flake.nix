{
  description = "42 C++ modules - clang 12 dev shell (matches 42 school)";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-23.11";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      clang12 = pkgs.llvmPackages_12.clang;
    in {
      devShells.${system}.default = pkgs.mkShell {
        packages = [
          clang12
          # expose `c++` as clang++ to match 42 school behaviour
          (pkgs.writeShellScriptBin "c++" ''exec "${clang12}/bin/clang++" "$@"'')
          (pkgs.writeShellScriptBin "cc"  ''exec "${clang12}/bin/clang"   "$@"'')
          pkgs.gnumake
          pkgs.valgrind
          pkgs.llvmPackages_12.lldb
          (pkgs.python3.withPackages (ps: [ ps.requests ]))
        ];
      };
    };
}

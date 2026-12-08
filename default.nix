let
  sources = import ./npins;
  pkgs = import sources.nixpkgs { };
in
{
  package = pkgs.callPackage ./nix/package.nix { stdenv = pkgs.clangStdenv; };
  shell   = pkgs.callPackage ./nix/shell.nix { };
}

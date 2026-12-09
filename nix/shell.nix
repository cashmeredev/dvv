{
  pkgs
}:
pkgs.mkShell {
  name = "dvv";

  packages = [
    pkgs.minisign
    pkgs.clang
  ];

  nativeBuildInputs = [ ];

  buildInputs = [
    pkgs.glibc.static
  ];

  env = { };

  shellHook = ''
  '';
}

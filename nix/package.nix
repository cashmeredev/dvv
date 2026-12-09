{
  lib,
  clangStdenv,
  glibc,
}:
clangStdenv.mkDerivation rec {
  pname = "dvv";
  version = "1.0.0";

  src = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.gitTracked ../.;
  };
  patches = [ ];

  nativeBuildInputs = [ ];
  buildflags = [
    "build/main"
  ];
  buildInputs = [
    glibc.static
  ];

  # unpackPhase = ''
  #   runHook preUnpack
  #   runHook postUnpack
  # '';

  # patchPhase = ''
  #   runHook prePatch
  #   runHook postPatch
  # '';

  # configurePhase = ''
  #   runHook preConfigure
  #   runHook postConfigure
  # '';

  buildPhase = ''
    runHook preBuild
    make build/main build/dvv-sign
    runHook postBuild
  '';

  doCheck = false;
  # checkPhase = ''
  #   runHook preCheck
  #   runHook postCheck
  # '';

  installPhase = ''
    runHook preInstall
    install -Dm755 build/main $out/bin/dvv
    install -Dm755 build/dvv-sign $out/bin/dvv-sign
    runHook postInstall
  '';

  doInstallCheck = true;
  # installCheckPhase = ''
  #   runHook preInstallCheck
  #   runHook postInstallCheck
  # '';

  meta = {
    description = "DVV is a small web server and command-line interface (CLI) that allows users to create profiles and verify their skills, profiles, and projects using cryptographic signatures.";
    homepage = "https://dvv.copland.systems";
    license = lib.licenses.mit;
    mainProgram = "dvv";
  };
}

{
  description = "libfprint and fprintd for FPC 10a5:a921";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = nixpkgs.legacyPackages.${system};
      libfprint = pkgs.callPackage ./packaging/nix/package.nix { };
      # The daemon's upstream integration tests require typelibs and virtual
      # drivers. This build runs the native libfprint unit suite instead.
      fprintd = (pkgs.fprintd.override { inherit libfprint; }).overrideAttrs (_: {
        doCheck = false;
      });
    in {
      packages.${system} = {
        inherit libfprint fprintd;
        default = libfprint;
      };
      nixosModules.default = { ... }: {
        services.fprintd.package = fprintd;
      };
    };
}

require "tmpdir"

desc "Run host-side configuration validation tests"
task :test do
  cc = ENV.fetch("CC", "cc")
  output = File.join(Dir.tmpdir, "picoruby_cyw43_ap_config_test")
  sh cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-Iinclude",
     "src/ap_config.c", "test/ap_config_test.c", "-o", output
  sh output
end

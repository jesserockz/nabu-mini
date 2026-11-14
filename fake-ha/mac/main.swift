// Mac test harness: the same bridge, without the phone.
// DEVICE=nabu-amoled.local KEY=... HA_URL=https://... HA_TOKEN=... ./fake-ha
import Foundation

MainActor.assumeIsolated {
  let env = ProcessInfo.processInfo.environment
  let bridge = Bridge()
  bridge.deviceHost = env["DEVICE"] ?? "nabu-amoled.local"
  bridge.deviceKey = env["KEY"] ?? ""
  bridge.haURL = env["HA_URL"] ?? ""
  bridge.haToken = env["HA_TOKEN"] ?? ""
  bridge.start()
  RunLoop.main.run()
}

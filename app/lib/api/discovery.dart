import 'dart:async';
import 'dart:io';

import 'package:multicast_dns/multicast_dns.dart';

/// A pot found on the local network via mDNS (`_autopot._tcp`).
class DiscoveredPot {
  const DiscoveredPot({
    required this.name,
    required this.host,
    required this.port,
  });
  final String name;
  final String host; // IPv4 address if resolved, else the mDNS target name
  final int port;

  /// What the app stores and passes to [ApiClient.baseUriFor].
  String get address => port == 80 ? host : 'http://$host:$port';
}

abstract class PotDiscovery {
  Future<List<DiscoveredPot>> discover({
    Duration timeout = const Duration(seconds: 4),
  });
}

/// Hook to hold the Android multicast lock while browsing (no-op elsewhere).
typedef MulticastLock = Future<void> Function(bool acquire);

class MdnsPotDiscovery implements PotDiscovery {
  MdnsPotDiscovery({this.multicastLock});

  final MulticastLock? multicastLock;
  static const service = '_autopot._tcp.local';

  @override
  Future<List<DiscoveredPot>> discover({
    Duration timeout = const Duration(seconds: 4),
  }) async {
    final client = MDnsClient(
      rawDatagramSocketFactory:
          (
            dynamic host,
            int port, {
            bool reuseAddress = true,
            bool reusePort = false,
            int ttl = 255,
          }) => RawDatagramSocket.bind(
            host,
            port,
            reuseAddress: reuseAddress,
            reusePort: !Platform.isWindows && reusePort,
            ttl: ttl,
          ),
    );
    final found = <String, DiscoveredPot>{};
    await multicastLock?.call(true);
    try {
      await client.start();
      await for (final ptr in client.lookup<PtrResourceRecord>(
        ResourceRecordQuery.serverPointer(service),
        timeout: timeout,
      )) {
        await for (final srv in client.lookup<SrvResourceRecord>(
          ResourceRecordQuery.service(ptr.domainName),
          timeout: const Duration(seconds: 2),
        )) {
          var host = srv.target;
          await for (final a in client.lookup<IPAddressResourceRecord>(
            ResourceRecordQuery.addressIPv4(srv.target),
            timeout: const Duration(seconds: 2),
          )) {
            host = a.address.address;
            break;
          }
          final name = ptr.domainName.split('.').first;
          found[host] = DiscoveredPot(name: name, host: host, port: srv.port);
        }
      }
    } on Object {
      // no network / socket error: report what was found so far
    } finally {
      client.stop();
      await multicastLock?.call(false);
    }
    return found.values.toList();
  }
}

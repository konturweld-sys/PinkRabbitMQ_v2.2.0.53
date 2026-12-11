import pytest
from amqp import *

@pytest.fixture
def com():
    com = connect()
    bind_queue(com, QUEUE)
    yield com


def test_declare_exchange():
    com = connect()
    make_exchange(com, "mk_exch")

def test_delete_exchange():
    com = connect()
    make_exchange(com, "mk_exch")
    del_exchange(com, "mk_exch")

def test_declare_queue():
    com = connect()
    make_queue(com, "mk_queue")

def test_declare_queue_twice():
    com = connect()
    make_queue(com, "mk_queue_2")
    try:
        (res, ret) = com.call_func("DeclareQueue", "mk_queue_2", False, False, False, True, 0, None)
        raise Exception("Must not be here")
    except RuntimeError as e:
        assert "PRECONDITION_FAILED" in str(e)

def test_delete_queue():
    com = connect()
    make_queue(com, "mk_queue")
    del_queue(com, "mk_queue")

def test_bind_queue():
    com = connect()
    bind_queue(com, "bind_queue")

def test_bind_unexistent():
    com = connect()
    make_exchange(com, "bunx_exch")
    try:
        res = com.call_proc("BindQueue", "unexistent", "bunx_exch", "#", None)
        raise Exception("Must not be here")
    except RuntimeError as e:
        assert "NOT_FOUND" in str(e)


def test_unbind_queue():
    com = connect()
    bind_queue(com, "ubind_queue")
    res = com.call_proc("UnbindQueue", "ubind_queue", "ubind_queue", "#")

def test_publish(com):
    res = com.call_proc("BasicPublish", QUEUE, QUEUE, "Test Message", 0, False, None)
    assert res

def test_publish_confirmed(com):
    res, ret = com.call_func("BasicPublishConfirmed", QUEUE, QUEUE, "Confirmed Message", 0, False, None, True)
    assert res
    result = json.loads(ret)
    assert result["status"] == "confirmed"
    assert result["publisherConfirmed"] is True
    assert result["routed"] is True
    assert result["mandatory"] is True
    assert result["outcomeCertain"] is True

    # The legacy transactional publisher must remain usable on its separate channel.
    assert com.call_proc("BasicPublish", QUEUE, QUEUE, "Legacy after confirmed", 0, False, None)


def test_publish_confirmed_russian_alias(com):
    res, ret = com.call_func("БазоваяПубликацияСПодтверждением", QUEUE, QUEUE, "Confirmed via Russian alias", 0, False, None, True)
    assert res
    result = json.loads(ret)
    assert result["status"] == "confirmed"
    assert result["publisherConfirmed"] is True
    assert result["routed"] is True


def test_publish_confirmed_rejects_unsupported_flags(com):
    try:
        com.call_func("BasicPublishConfirmed", QUEUE, QUEUE, "Invalid flags", 12345, False, None, True)
        raise AssertionError("Non-zero flags must be rejected")
    except RuntimeError as error:
        assert "flags=0 only" in str(error)


def test_publish_confirmed_with_consumer():
    com = connect()
    bind_queue(com, QUEUE)
    consumer = consume(com, QUEUE)
    message = "Confirmed publication with active consumer"

    res, ret = com.call_func("BasicPublishConfirmed", QUEUE, QUEUE, message, 0, False, None, True)
    assert res
    result = json.loads(ret)
    assert result["status"] == "confirmed"
    assert result["routed"] is True

    body = [""]
    tag = [0]
    receive_res, received = com.call_func("BasicConsumeMessage", consumer, body, tag, 10000)
    assert receive_res
    assert received
    assert body[0] == message
    assert com.call_proc("BasicAck", tag[0])


def test_publish_confirmed_nack():
    com = connect()
    queue = "confirmed_nack_queue"
    arguments = json.dumps({"x-max-length": 1, "x-overflow": "reject-publish"})
    res, ret = com.call_func("DeclareQueue", queue, False, True, False, False, 0, arguments)
    assert res
    assert ret == queue

    first_res, first_json = com.call_func("BasicPublishConfirmed", "", queue, "First message", 0, False, None, True)
    assert first_res
    first = json.loads(first_json)
    assert first["status"] == "confirmed"

    second_res, second_json = com.call_func("BasicPublishConfirmed", "", queue, "Second message must be rejected", 0, False, None, True)
    assert second_res
    second = json.loads(second_json)
    assert second["status"] == "nack"
    assert second["publisherConfirmed"] is False
    assert second["outcomeCertain"] is True

    assert com.call_proc("DeleteQueue", queue, False, False)


def test_publish_confirmed_unroutable():
    com = connect()
    exchange = "confirmed_unroutable_exchange"
    assert com.call_proc("DeclareExchange", exchange, "topic", False, True, False, None)

    res, ret = com.call_func("BasicPublishConfirmed", exchange, "no.route", "Must be returned", 0, False, None, True)
    assert res
    result = json.loads(ret)
    assert result["status"] == "returned"
    assert result["publisherConfirmed"] is True
    assert result["routed"] is False
    assert result["returnCode"] == 312
    assert result["returnText"] == "NO_ROUTE"
    assert result["outcomeCertain"] is True


def test_publish_confirmed_unroutable_nonmandatory():
    com = connect()
    exchange = "confirmed_unroutable_nonmandatory_exchange"
    assert com.call_proc("DeclareExchange", exchange, "topic", False, True, False, None)

    res, ret = com.call_func("BasicPublishConfirmed", exchange, "no.route", "Unroutable but acknowledged", 0, False, None, False)
    assert res
    result = json.loads(ret)
    assert result["status"] == "confirmed"
    assert result["publisherConfirmed"] is True
    assert result["routed"] is None
    assert result["mandatory"] is False


def test_consume(com):
    bind_queue(com, QUEUE)
    ctag = consume(com, QUEUE)
    assert len(ctag)>0

def test_ack(com):
    msg = "ack test"
    publish(com, QUEUE, msg)
    msg, tag = receive(com, QUEUE, msg)
    res = com.call_proc("BasicAck", tag)
    assert res

def test_nack(com):
    msg = "nack test"
    publish(com, QUEUE, msg)
    msg, tag = receive(com, QUEUE, msg)
    res = com.call_proc("BasicReject", tag)
    assert res

def test_cancel(com):
    ctag = consume(com, QUEUE)
    assert len(ctag) > 0
    res = com.call_proc("BasicCancel", ctag)
    assert res

def test_consume_msg(com):
    publish(com, "constest", "Test Consume Msg")
    ctag = consume(com, "constest")
    msg = [""]
    mtag = [-1]
    res, ret = com.call_func("BasicConsumeMessage", ctag, msg, mtag, 10000)
    assert res
    assert ret
    assert msg[0] == "Test Consume Msg"
    assert mtag[0] > -1

def test_consume_nomsg(com):
    ctag = consume(com, QUEUE)
    msg = ["msg"]
    mtag = [1]
    while True:
        res, ret = com.call_func("BasicConsumeMessage", ctag, msg, mtag, 100)
        if not ret:
            break
    assert res
    assert msg[0] == None
    assert mtag[0] == 0
